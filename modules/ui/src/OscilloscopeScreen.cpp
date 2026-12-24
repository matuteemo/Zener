#include <zener/ui/OscilloscopeScreen.hpp>

#include "EngineeringText.hpp"

#include <QColor>
#include <QMarginsF>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>

#include <algorithm>
#include <cmath>

namespace zener::ui {

namespace {

constexpr QColor backgroundColor(0xf5, 0xf4, 0xef);
constexpr QColor gridColor(0xdc, 0xdb, 0xd3);
constexpr QColor centerLineColor(0xb8, 0xb6, 0xaa);
constexpr QColor inkColor(0x2f, 0x34, 0x3b);
constexpr QColor triggerColor(0x8a, 0x6d, 0x3b);
constexpr QColor cursorColor(0x5c, 0x6f, 0x68);
constexpr std::array<QColor, 2> channelColors{QColor(0x2b, 0x6c, 0xb0), QColor(0xb8, 0x4a, 0x14)};
constexpr QMarginsF screenMargins(16, 16, 16, 22);
constexpr int horizontalDivisions = 10;
constexpr double cursorHitRadius = 8.0;
constexpr double traceWidth = 1.6;

double spanOf(const contracts::OscilloscopeSettings& settings, const instruments::OscilloscopeView& view)
{
    if (view.end > view.start) {
        return view.end - view.start;
    }
    return std::max(settings.seconds_per_division, 1e-12) * horizontalDivisions;
}

double startOf(const contracts::OscilloscopeSettings& settings, const instruments::OscilloscopeView& view)
{
    return view.end > view.start ? view.start : settings.delay;
}

int verticalDivisionsOf(const contracts::OscilloscopeSettings& settings)
{
    return static_cast<int>(std::max<std::int64_t>(settings.vertical_divisions, 1));
}

const contracts::OscilloscopeChannel& channelOf(const contracts::OscilloscopeSettings& settings, std::size_t index)
{
    return index == 0 ? settings.channel_1 : settings.channel_2;
}

double voltsPerDivisionOf(const contracts::OscilloscopeSettings& settings, std::size_t index)
{
    const auto value = channelOf(settings, index).volts_per_division;
    return value > 0.0 && std::isfinite(value) ? value : 1.0;
}

}

OscilloscopeScreen::OscilloscopeScreen(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(420, 240);
    setMouseTracking(true);
}

void OscilloscopeScreen::setSettings(const contracts::OscilloscopeSettings& settings)
{
    shownSettings = settings;
    update();
}

void OscilloscopeScreen::setView(const instruments::OscilloscopeView& view)
{
    shownView = view;
    if (showCursors && !cursorsInitialized) {
        ensureCursorsInitialized();
    }
    update();
}

void OscilloscopeScreen::setCursorsVisible(bool visible)
{
    showCursors = visible;
    if (visible && !cursorsInitialized) {
        ensureCursorsInitialized();
    }
    update();
    emit cursorsChanged();
}

bool OscilloscopeScreen::cursorsVisible() const
{
    return showCursors;
}

QRectF OscilloscopeScreen::plotArea() const
{
    return QRectF(rect()).marginsRemoved(screenMargins);
}

std::optional<QPointF> OscilloscopeScreen::toView(std::size_t channel, double time, double value) const
{
    if (channel >= instruments::oscilloscopeChannels) {
        return std::nullopt;
    }
    const auto area = plotArea();
    const auto span = spanOf(shownSettings, shownView);
    const auto start = startOf(shownSettings, shownView);
    const auto vdiv = voltsPerDivisionOf(shownSettings, channel);
    const auto pos = channelOf(shownSettings, channel).position;
    const auto divisions = static_cast<double>(verticalDivisionsOf(shownSettings));
    const auto x = area.left() + area.width() * (time - start) / span;
    const auto y = area.center().y() - (value / vdiv + pos) * (area.height() / divisions);
    return QPointF(x, y);
}

QString OscilloscopeScreen::cursorReadoutText() const
{
    if (!showCursors) {
        return {};
    }
    const auto dt = std::abs(timeCursors[1] - timeCursors[0]);
    const auto dv = std::abs(valueCursors[1] - valueCursors[0]);
    QString text = "Δt: " + engineeringText(dt, "s");
    if (dt > 0.0) {
        text += " (1/Δt: " + engineeringText(1.0 / dt, "Hz") + ")";
    }
    text += "  ΔV: " + engineeringText(dv, "V");
    return text;
}

void OscilloscopeScreen::draw(QPainter& painter) const
{
    const auto area = plotArea();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), backgroundColor);
    drawGrid(painter, area);
    drawTrigger(painter, area);
    painter.save();
    painter.setClipRect(area);
    drawChannel(painter, area, 0);
    drawChannel(painter, area, 1);
    if (showCursors && cursorsInitialized) {
        drawCursors(painter, area);
    }
    painter.restore();
}

void OscilloscopeScreen::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    draw(painter);
}

void OscilloscopeScreen::mousePressEvent(QMouseEvent* event)
{
    if (!showCursors || event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    ensureCursorsInitialized();
    dragging = cursorAt(event->position());
    if (dragging != DragTarget::None) {
        event->accept();
    }
}

void OscilloscopeScreen::mouseMoveEvent(QMouseEvent* event)
{
    if (dragging == DragTarget::None) {
        QWidget::mouseMoveEvent(event);
        return;
    }
    const auto area = plotArea();
    const auto start = startOf(shownSettings, shownView);
    const auto span = spanOf(shownSettings, shownView);
    const auto vdiv = voltsPerDivisionOf(shownSettings, 0);
    const auto divisions = static_cast<double>(verticalDivisionsOf(shownSettings));
    const auto clampedX = std::clamp(event->position().x(), area.left(), area.right());
    const auto clampedY = std::clamp(event->position().y(), area.top(), area.bottom());
    const auto time = start + span * (clampedX - area.left()) / std::max(area.width(), 1.0);
    const auto value = ((area.center().y() - clampedY) / (std::max(area.height(), 1.0) / divisions) -
                        shownSettings.channel_1.position) *
                       vdiv;
    switch (dragging) {
    case DragTarget::TimeA:
        timeCursors[0] = time;
        break;
    case DragTarget::TimeB:
        timeCursors[1] = time;
        break;
    case DragTarget::ValueA:
        valueCursors[0] = value;
        break;
    case DragTarget::ValueB:
        valueCursors[1] = value;
        break;
    case DragTarget::None:
        break;
    }
    update();
    emit cursorsChanged();
}

void OscilloscopeScreen::mouseReleaseEvent(QMouseEvent*)
{
    dragging = DragTarget::None;
}

void OscilloscopeScreen::ensureCursorsInitialized()
{
    if (cursorsInitialized) {
        return;
    }
    const auto start = startOf(shownSettings, shownView);
    const auto span = spanOf(shownSettings, shownView);
    const auto vdiv = voltsPerDivisionOf(shownSettings, 0);
    const auto centerValue = -shownSettings.channel_1.position * vdiv;
    timeCursors = {start + 0.25 * span, start + 0.75 * span};
    valueCursors = {centerValue - vdiv, centerValue + vdiv};
    cursorsInitialized = true;
}

void OscilloscopeScreen::drawGrid(QPainter& painter, const QRectF& area) const
{
    const auto vertical = verticalDivisionsOf(shownSettings);
    for (int col = 0; col <= horizontalDivisions; ++col) {
        const auto x = area.left() + area.width() * col / horizontalDivisions;
        painter.setPen(col == horizontalDivisions / 2 ? centerLineColor : gridColor);
        painter.drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()));
    }
    for (int row = 0; row <= vertical; ++row) {
        const auto y = area.top() + area.height() * row / vertical;
        painter.setPen(row * 2 == vertical ? centerLineColor : gridColor);
        painter.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
    }
    painter.setPen(inkColor);
    painter.drawText(QRectF(area.left(), area.bottom() + 2, area.width(), 18), Qt::AlignCenter,
                     engineeringText(spanOf(shownSettings, shownView) / horizontalDivisions, "s/div"));
}

void OscilloscopeScreen::drawTrigger(QPainter& painter, const QRectF& area) const
{
    const auto triggerChannel = shownSettings.trigger.channel == 2 ? 1U : 0U;
    if (shownView.triggerTime) {
        if (const auto point = toView(triggerChannel, *shownView.triggerTime, shownSettings.trigger.level)) {
            painter.setPen(QPen(triggerColor, 1, Qt::DotLine));
            painter.drawLine(QPointF(point->x(), area.top()), QPointF(point->x(), area.bottom()));
        }
    }
    if (const auto levelPoint = toView(triggerChannel, startOf(shownSettings, shownView), shownSettings.trigger.level)) {
        if (area.top() <= levelPoint->y() && levelPoint->y() <= area.bottom()) {
            painter.setPen(QPen(triggerColor, 1, Qt::DashLine));
            painter.drawLine(QPointF(area.left(), levelPoint->y()), QPointF(area.left() + 12, levelPoint->y()));
        }
    }
}

void OscilloscopeScreen::drawChannel(QPainter& painter, const QRectF& area, std::size_t channel) const
{
    const auto& columns = shownView.channels[channel].columns;
    if (columns.empty()) {
        return;
    }
    const auto step = area.width() / static_cast<double>(columns.size());
    painter.setPen(QPen(channelColors[channel], traceWidth));
    std::optional<QPointF> previous;
    for (std::size_t index = 0; index < columns.size(); ++index) {
        if (!columns[index]) {
            continue;
        }
        const auto x = area.left() + (static_cast<double>(index) + 0.5) * step;
        const auto lowPoint = toView(channel, startOf(shownSettings, shownView), columns[index]->lowest);
        const auto highPoint = toView(channel, startOf(shownSettings, shownView), columns[index]->highest);
        if (!lowPoint || !highPoint) {
            continue;
        }
        const QPointF mid(x, (lowPoint->y() + highPoint->y()) / 2.0);
        if (columns[index]->lowest == columns[index]->highest) {
            if (previous) {
                painter.drawLine(*previous, mid);
            } else {
                painter.drawPoint(mid);
            }
        } else {
            painter.drawLine(QPointF(x, lowPoint->y()), QPointF(x, highPoint->y()));
            if (previous) {
                painter.drawLine(*previous, QPointF(x, highPoint->y()));
            }
        }
        previous = mid;
    }
}

void OscilloscopeScreen::drawCursors(QPainter& painter, const QRectF& area) const
{
    painter.setPen(QPen(cursorColor, 1, Qt::DashLine));
    for (const auto time : timeCursors) {
        if (const auto point = toView(0, time, 0.0)) {
            painter.drawLine(QPointF(point->x(), area.top()), QPointF(point->x(), area.bottom()));
        }
    }
    for (const auto value : valueCursors) {
        if (const auto point = toView(0, startOf(shownSettings, shownView), value)) {
            painter.drawLine(QPointF(area.left(), point->y()), QPointF(area.right(), point->y()));
        }
    }
}

OscilloscopeScreen::DragTarget OscilloscopeScreen::cursorAt(QPointF position) const
{
    double bestDistance = cursorHitRadius;
    auto target = DragTarget::None;
    const auto check = [&](DragTarget candidate, double distance) {
        if (distance <= bestDistance) {
            bestDistance = distance;
            target = candidate;
        }
    };
    const std::array timeTargets{DragTarget::TimeA, DragTarget::TimeB};
    for (std::size_t index = 0; index < timeCursors.size(); ++index) {
        if (const auto point = toView(0, timeCursors[index], 0.0)) {
            check(timeTargets[index], std::abs(position.x() - point->x()));
        }
    }
    const std::array valueTargets{DragTarget::ValueA, DragTarget::ValueB};
    for (std::size_t index = 0; index < valueCursors.size(); ++index) {
        if (const auto point = toView(0, startOf(shownSettings, shownView), valueCursors[index])) {
            check(valueTargets[index], std::abs(position.y() - point->y()));
        }
    }
    return target;
}

}
