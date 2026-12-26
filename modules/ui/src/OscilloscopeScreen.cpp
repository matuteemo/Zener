#include <zener/ui/OscilloscopeScreen.hpp>

#include "EngineeringText.hpp"

#include <QColor>
#include <QFontDatabase>
#include <QLineF>
#include <QMarginsF>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <QVector>

#include <algorithm>
#include <cmath>

namespace zener::ui {

namespace {

constexpr QColor chassisColor(0x22, 0x25, 0x29);
constexpr QColor screenColor(0x18, 0x1b, 0x1f);
constexpr QColor bezelDarkColor(0x10, 0x14, 0x18);
constexpr QColor bezelLightColor(0x32, 0x3b, 0x45);
constexpr QColor gridColor(0x26, 0x30, 0x38);
constexpr QColor centerLineColor(0x39, 0x46, 0x52);
constexpr QColor inkColor(0xd5, 0xdd, 0xe5);
constexpr QColor mutedInkColor(0x8e, 0x9a, 0xa6);
constexpr QColor triggerColor(0xb0, 0x9a, 0x5b);
constexpr QColor cursorColor(0x7b, 0x9e, 0x93);
constexpr QColor overlayBgColor(0x12, 0x16, 0x1b, 208);
constexpr QColor overlayBorderColor(0x38, 0x43, 0x4f);
constexpr QColor holdBgColor(0x3e, 0x31, 0x1e, 224);
constexpr QColor holdBorderColor(0xc8, 0x9a, 0x4b);
constexpr QColor holdInkColor(0xe4, 0xbe, 0x76);
constexpr std::array<QColor, 2> channelColors{QColor(0x5b, 0x9b, 0xd5), QColor(0xd1, 0x94, 0x4c)};
constexpr QMarginsF screenMargins(14, 14, 14, 24);
constexpr int horizontalDivisions = 10;
constexpr double cursorHitRadius = 8.0;
constexpr double traceWidth = 1.75;
constexpr double overlayMargin = 8.0;
constexpr double overlayMaxWidth = 276.0;
constexpr double overlayHeight = 92.0;
constexpr double overlayRowHeight = 38.5;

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

QString unitOf(const contracts::OscilloscopeChannel& channel)
{
    return channel.source && !channel.source->pin ? "A" : "V";
}

QFont monospaceFont(double pointSize)
{
    auto font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setPointSizeF(pointSize);
    return font;
}

QString formatOverlayChannel(const std::optional<calc::Metrics>& metrics, const QString& unit)
{
    if (!metrics) {
        return "No signal";
    }
    const auto freq = metrics->frequency ? engineeringText(*metrics->frequency, "Hz") : QString("--");
    return "Vpp " + engineeringText(metrics->peakToPeak, unit) + "  RMS " + engineeringText(metrics->rms, unit) +
           "  F " + freq + "\nMin " + engineeringText(metrics->minimum, unit) + "  Max " +
           engineeringText(metrics->maximum, unit) + "  Mean " + engineeringText(metrics->mean, unit);
}

}

OscilloscopeScreen::OscilloscopeScreen(QWidget* parent)
    : QWidget(parent)
    , footerFont(monospaceFont(8.5))
    , overlayFont(monospaceFont(7.8))
    , holdFont(monospaceFont(8.5))
{
    holdFont.setBold(true);
    setMinimumSize(440, 260);
    setMouseTracking(true);
}

void OscilloscopeScreen::setSettings(const contracts::OscilloscopeSettings& settings)
{
    shownSettings = settings;
    refreshDisplayedStats(true);
    update();
}

void OscilloscopeScreen::setChannelUnits(std::array<QString, instruments::oscilloscopeChannels> units)
{
    if (explicitUnits == units) {
        return;
    }
    explicitUnits = std::move(units);
    refreshDisplayedStats(true);
    update();
}

QString OscilloscopeScreen::channelUnit(std::size_t index) const
{
    return !explicitUnits[index].isEmpty() ? explicitUnits[index] : unitOf(channelOf(shownSettings, index));
}

void OscilloscopeScreen::setView(const instruments::OscilloscopeView& view)
{
    shownView = view;
    refreshDisplayedStats(false);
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

void OscilloscopeScreen::setStatsVisible(bool visible)
{
    if (showStats != visible) {
        showStats = visible;
        update();
    }
}

bool OscilloscopeScreen::statsVisible() const
{
    return showStats;
}

void OscilloscopeScreen::setChannelVisible(std::size_t channel, bool visible)
{
    const auto before = cursorChannel();
    visibleChannels.at(channel) = visible;
    const auto now = cursorChannel();
    if (before != now) {
        for (auto& value : valueCursors) {
            const auto divisions =
                value / voltsPerDivisionOf(shownSettings, before) + channelOf(shownSettings, before).position;
            value = (divisions - channelOf(shownSettings, now).position) * voltsPerDivisionOf(shownSettings, now);
        }
    }
    overlayCacheDirty = true;
    update();
    emit cursorsChanged();
}

void OscilloscopeScreen::setDisplayHeld(bool held)
{
    if (heldDisplay != held) {
        heldDisplay = held;
        refreshDisplayedStats(true);
        update();
    }
}

bool OscilloscopeScreen::displayHeld() const
{
    return heldDisplay;
}

void OscilloscopeScreen::setStatsThrottleMilliseconds(int milliseconds)
{
    statsThrottleMs = std::max(0, milliseconds);
    if (statsThrottleMs == 0) {
        refreshDisplayedStats(true);
        update();
    }
}

QString OscilloscopeScreen::statsOverlayText(std::size_t channel) const
{
    if (channel >= instruments::oscilloscopeChannels) {
        return {};
    }
    return displayedStatsText[channel];
}

QRectF OscilloscopeScreen::statsOverlayRect() const
{
    const auto rows = std::ranges::count(visibleChannels, true);
    if (!showStats || rows == 0) {
        return {};
    }
    const auto area = plotArea();
    if (area.width() < 120.0 || area.height() < 80.0) {
        return {};
    }
    const double maxAllowedWidth = std::max(100.0, area.width() * 0.48 - overlayMargin);
    const double width = std::min(overlayMaxWidth, maxAllowedWidth);
    const double fullHeight =
        overlayHeight - static_cast<double>(instruments::oscilloscopeChannels - static_cast<std::size_t>(rows)) *
                            overlayRowHeight;
    const double height = std::min(fullHeight, area.height() - 2.0 * overlayMargin);
    return QRectF(area.right() - overlayMargin - width, area.top() + overlayMargin, width, height);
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
    const auto dt = std::abs(timeCursors[1] - timeCursors[0]) * spanOf(shownSettings, shownView);
    const auto dv = std::abs(valueCursors[1] - valueCursors[0]);
    QString text = "Δt: " + engineeringText(dt, "s");
    if (dt > 0.0) {
        text += " (1/Δt: " + engineeringText(1.0 / dt, "Hz") + ")";
    }
    text += "  ΔV: " + engineeringText(dv, channelUnit(cursorChannel()));
    return text;
}

void OscilloscopeScreen::draw(QPainter& painter) const
{
    const auto area = plotArea();
    const double dpr = painter.device() != nullptr ? painter.device()->devicePixelRatioF() : devicePixelRatioF();
    ensureGraticuleCache(dpr);
    painter.drawImage(QPoint(0, 0), graticuleCache);

    painter.save();
    drawTrigger(painter, area);
    painter.setClipRect(area);
    for (std::size_t channel = 0; channel < visibleChannels.size(); ++channel) {
        if (visibleChannels[channel]) {
            drawChannel(painter, area, channel);
        }
    }
    if (showCursors && cursorsInitialized) {
        drawCursors(painter, area);
    }
    if (showStats) {
        drawStatsOverlay(painter);
    }
    if (heldDisplay) {
        drawHoldBadge(painter, area);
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
    const auto vdiv = voltsPerDivisionOf(shownSettings, cursorChannel());
    const auto divisions = static_cast<double>(verticalDivisionsOf(shownSettings));
    const auto clampedX = std::clamp(event->position().x(), area.left(), area.right());
    const auto clampedY = std::clamp(event->position().y(), area.top(), area.bottom());
    const auto time = (clampedX - area.left()) / std::max(area.width(), 1.0);
    const auto value = ((area.center().y() - clampedY) / (std::max(area.height(), 1.0) / divisions) -
                        channelOf(shownSettings, cursorChannel()).position) *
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
    const auto vdiv = voltsPerDivisionOf(shownSettings, cursorChannel());
    const auto centerValue = -channelOf(shownSettings, cursorChannel()).position * vdiv;
    valueCursors = {centerValue - vdiv, centerValue + vdiv};
    cursorsInitialized = true;
}

void OscilloscopeScreen::refreshDisplayedStats(bool force)
{
    const bool presenceChanged =
        (displayedMetrics[0].has_value() != shownView.channels[0].metrics.has_value()) ||
        (displayedMetrics[1].has_value() != shownView.channels[1].metrics.has_value());
    const bool due = force || !hasDisplayedStats || presenceChanged || statsThrottleMs <= 0 || !statsClock.isValid() ||
                     statsClock.elapsed() >= statsThrottleMs;
    if (!due) {
        return;
    }
    displayedMetrics[0] = shownView.channels[0].metrics;
    displayedMetrics[1] = shownView.channels[1].metrics;
    const std::array<QString, 2> updated{
        formatOverlayChannel(displayedMetrics[0], channelUnit(0)),
        formatOverlayChannel(displayedMetrics[1], channelUnit(1))};
    if (updated != displayedStatsText || !hasDisplayedStats) {
        displayedStatsText = updated;
        overlayCacheDirty = true;
    }
    hasDisplayedStats = true;
    statsClock.restart();
}

void OscilloscopeScreen::ensureGraticuleCache(double devicePixelRatio) const
{
    const double safeDpr = std::max(1.0, devicePixelRatio);
    const auto spanText = engineeringText(spanOf(shownSettings, shownView) / horizontalDivisions, "s/div");
    const CacheKey key{.size = size(),
                       .devicePixelRatio = safeDpr,
                       .verticalDivisions = verticalDivisionsOf(shownSettings),
                       .spanLabel = spanText,
                       .ch1VoltsPerDiv = voltsPerDivisionOf(shownSettings, 0),
                       .ch2VoltsPerDiv = voltsPerDivisionOf(shownSettings, 1),
                       .ch1Unit = channelUnit(0),
                       .ch2Unit = channelUnit(1),
                       .visibleChannels = visibleChannels};
    if (!graticuleCache.isNull() && graticuleKey == key) {
        return;
    }
    const QSize pixelSize(std::max(1, static_cast<int>(std::ceil(width() * safeDpr))),
                          std::max(1, static_cast<int>(std::ceil(height() * safeDpr))));
    graticuleCache = QImage(pixelSize, QImage::Format_RGB32);
    graticuleCache.setDevicePixelRatio(safeDpr);
    graticuleCache.fill(chassisColor);
    QPainter cachePainter(&graticuleCache);
    drawStaticBackdrop(cachePainter, plotArea());
    graticuleKey = key;
}

void OscilloscopeScreen::drawStaticBackdrop(QPainter& painter, const QRectF& area) const
{
    painter.fillRect(rect(), chassisColor);
    painter.fillRect(area, screenColor);
    drawGrid(painter, area);

    painter.setPen(QPen(bezelDarkColor, 1.5));
    painter.drawLine(area.topLeft(), area.topRight());
    painter.drawLine(area.topLeft(), area.bottomLeft());
    painter.setPen(QPen(bezelLightColor, 1.0));
    painter.drawLine(area.bottomLeft(), area.bottomRight());
    painter.drawLine(area.topRight(), area.bottomRight());

    painter.setFont(footerFont);
    const double footerTop = area.bottom() + 4.0;
    const double footerHeight = 16.0;
    for (std::size_t channel = 0; channel < visibleChannels.size(); ++channel) {
        if (!visibleChannels[channel]) {
            continue;
        }
        painter.setPen(channelColors[channel]);
        painter.drawText(QRectF(area.left() + 136.0 * static_cast<double>(channel), footerTop, 130.0, footerHeight),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QString("CH%1 ").arg(channel + 1) +
                             engineeringText(voltsPerDivisionOf(shownSettings, channel),
                                             channelUnit(channel) + "/div"));
    }
    painter.setPen(mutedInkColor);
    painter.drawText(QRectF(area.left(), footerTop, area.width(), footerHeight), Qt::AlignRight | Qt::AlignVCenter,
                     engineeringText(spanOf(shownSettings, shownView) / horizontalDivisions, "s/div"));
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
    painter.setPen(centerLineColor);
    const double midY = area.center().y();
    const double midX = area.center().x();
    for (int tick = 1; tick < horizontalDivisions * 5; ++tick) {
        const double x = area.left() + area.width() * tick / (horizontalDivisions * 5.0);
        painter.drawLine(QPointF(x, midY - 2.5), QPointF(x, midY + 2.5));
    }
    for (int tick = 1; tick < vertical * 5; ++tick) {
        const double y = area.top() + area.height() * tick / (vertical * 5.0);
        painter.drawLine(QPointF(midX - 2.5, y), QPointF(midX + 2.5, y));
    }
}

void OscilloscopeScreen::drawTrigger(QPainter& painter, const QRectF& area) const
{
    const auto triggerChannel = shownSettings.trigger.channel == 2 ? 1U : 0U;
    if (shownView.triggerTime) {
        if (const auto point = toView(triggerChannel, *shownView.triggerTime, shownSettings.trigger.level)) {
            if (area.left() <= point->x() && point->x() <= area.right()) {
                painter.setPen(QPen(triggerColor, 1.0, Qt::DotLine));
                painter.drawLine(QPointF(point->x(), area.top()), QPointF(point->x(), area.bottom()));
            }
        }
    }
    if (const auto levelPoint = toView(triggerChannel, startOf(shownSettings, shownView), shownSettings.trigger.level)) {
        if (area.top() <= levelPoint->y() && levelPoint->y() <= area.bottom()) {
            painter.setPen(QPen(triggerColor, 1.0, Qt::DashLine));
            painter.drawLine(QPointF(area.left(), levelPoint->y()), QPointF(area.left() + 14.0, levelPoint->y()));
            QPolygonF marker;
            marker << QPointF(area.left() - 1.0, levelPoint->y() - 4.0)
                   << QPointF(area.left() + 6.0, levelPoint->y())
                   << QPointF(area.left() - 1.0, levelPoint->y() + 4.0);
            painter.setPen(Qt::NoPen);
            painter.setBrush(triggerColor);
            painter.drawPolygon(marker);
        }
    }
}

void OscilloscopeScreen::drawChannel(QPainter& painter, const QRectF& area, std::size_t channel) const
{
    const auto& columns = shownView.channels[channel].columns;
    if (columns.empty()) {
        return;
    }
    const double step = area.width() / static_cast<double>(columns.size());
    const double vdiv = voltsPerDivisionOf(shownSettings, channel);
    const double pos = channelOf(shownSettings, channel).position;
    const double pixelsPerDiv = area.height() / static_cast<double>(verticalDivisionsOf(shownSettings));
    const double centerY = area.center().y();
    const auto yOf = [&](double value) { return centerY - (value / vdiv + pos) * pixelsPerDiv; };

    QPolygonF trace;
    trace.reserve(static_cast<qsizetype>(columns.size()));
    QVector<QLineF> envelopes;
    envelopes.reserve(static_cast<qsizetype>(columns.size()));
    for (std::size_t index = 0; index < columns.size(); ++index) {
        if (!columns[index]) {
            continue;
        }
        const double x = area.left() + (static_cast<double>(index) + 0.5) * step;
        const double lowY = yOf(columns[index]->lowest);
        const double highY = yOf(columns[index]->highest);
        trace.append(QPointF(x, (lowY + highY) * 0.5));
        if (std::abs(lowY - highY) >= 1.0) {
            envelopes.append(QLineF(QPointF(x, highY), QPointF(x, lowY)));
        }
    }
    if (trace.isEmpty()) {
        return;
    }
    if (!envelopes.isEmpty()) {
        painter.setRenderHint(QPainter::Antialiasing, false);
        painter.setPen(QPen(channelColors[channel], 1.0));
        painter.drawLines(envelopes);
    }
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(channelColors[channel], traceWidth, Qt::SolidLine, Qt::FlatCap, Qt::BevelJoin));
    if (trace.size() == 1) {
        painter.drawPoint(trace.front());
    } else {
        painter.drawPolyline(trace);
    }
    painter.setRenderHint(QPainter::Antialiasing, false);
}

void OscilloscopeScreen::drawCursors(QPainter& painter, const QRectF& area) const
{
    painter.setPen(QPen(cursorColor, 1.0, Qt::DashLine));
    for (const auto time : timeCursors) {
        painter.drawLine(QPointF(cursorX(time), area.top()), QPointF(cursorX(time), area.bottom()));
    }
    for (const auto value : valueCursors) {
        if (const auto point = toView(cursorChannel(), startOf(shownSettings, shownView), value)) {
            painter.drawLine(QPointF(area.left(), point->y()), QPointF(area.right(), point->y()));
        }
    }
}

void OscilloscopeScreen::ensureOverlayCache(double devicePixelRatio) const
{
    const auto box = statsOverlayRect();
    if (box.isEmpty()) {
        return;
    }
    const double safeDpr = std::max(1.0, devicePixelRatio);
    const QSize logicalSize(std::max(1, static_cast<int>(std::ceil(box.width()))),
                            std::max(1, static_cast<int>(std::ceil(box.height()))));
    if (!overlayCacheDirty && !overlayCache.isNull() && overlayCacheSize == logicalSize && overlayCacheDpr == safeDpr) {
        return;
    }
    const QSize pixelSize(std::max(1, static_cast<int>(std::ceil(logicalSize.width() * safeDpr))),
                          std::max(1, static_cast<int>(std::ceil(logicalSize.height() * safeDpr))));
    overlayCache = QImage(pixelSize, QImage::Format_ARGB32_Premultiplied);
    overlayCache.setDevicePixelRatio(safeDpr);
    overlayCache.fill(Qt::transparent);

    QPainter cachePainter(&overlayCache);
    cachePainter.setRenderHint(QPainter::Antialiasing);
    const QRectF localBox(0.5, 0.5, static_cast<double>(logicalSize.width()) - 1.0,
                          static_cast<double>(logicalSize.height()) - 1.0);
    cachePainter.setPen(QPen(overlayBorderColor, 1.0));
    cachePainter.setBrush(overlayBgColor);
    cachePainter.drawRoundedRect(localBox, 4.0, 4.0);

    const double pad = 7.0;
    const double innerWidth = localBox.width() - 2.0 * pad;
    const double rowHeight = (localBox.height() - 2.0 * pad) /
                             static_cast<double>(std::ranges::count(visibleChannels, true));
    cachePainter.setFont(overlayFont);

    double top = localBox.top() + pad;
    for (std::size_t channel = 0; channel < instruments::oscilloscopeChannels; ++channel) {
        if (!visibleChannels[channel]) {
            continue;
        }
        if (channel == 1 && visibleChannels[0]) {
            cachePainter.setPen(QPen(overlayBorderColor, 1.0));
            cachePainter.drawLine(QPointF(localBox.left() + pad, top - 2.0),
                                  QPointF(localBox.right() - pad, top - 2.0));
        }
        const QRectF tagRect(localBox.left() + pad, top + 2.0, 24.0, rowHeight - 4.0);
        cachePainter.setPen(channelColors[channel]);
        cachePainter.drawText(tagRect, Qt::AlignLeft | Qt::AlignTop, QString("CH%1").arg(channel + 1));

        const QRectF metricsRect(localBox.left() + pad + 28.0, top, innerWidth - 28.0, rowHeight);
        cachePainter.setPen(displayedMetrics[channel] ? inkColor : mutedInkColor);
        cachePainter.drawText(metricsRect, Qt::AlignLeft | Qt::AlignVCenter, displayedStatsText[channel]);
        top += rowHeight;
    }
    overlayCacheSize = logicalSize;
    overlayCacheDpr = safeDpr;
    overlayCacheDirty = false;
}

void OscilloscopeScreen::drawStatsOverlay(QPainter& painter) const
{
    const auto box = statsOverlayRect();
    if (box.isEmpty()) {
        return;
    }
    const double dpr = painter.device() != nullptr ? painter.device()->devicePixelRatioF() : devicePixelRatioF();
    ensureOverlayCache(dpr);
    painter.drawImage(box.topLeft(), overlayCache);
}

void OscilloscopeScreen::drawHoldBadge(QPainter& painter, const QRectF& area) const
{
    const QRectF badge(area.left() + overlayMargin, area.top() + overlayMargin, 54.0, 20.0);
    painter.setPen(QPen(holdBorderColor, 1.0));
    painter.setBrush(holdBgColor);
    painter.drawRoundedRect(badge, 3.0, 3.0);
    painter.setFont(holdFont);
    painter.setPen(holdInkColor);
    painter.drawText(badge, Qt::AlignCenter, "HOLD");
}

std::size_t OscilloscopeScreen::cursorChannel() const
{
    return !visibleChannels[0] && visibleChannels[1] ? 1 : 0;
}

double OscilloscopeScreen::cursorX(double timeCursor) const
{
    const auto area = plotArea();
    return area.left() + area.width() * timeCursor;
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
        check(timeTargets[index], std::abs(position.x() - cursorX(timeCursors[index])));
    }
    const std::array valueTargets{DragTarget::ValueA, DragTarget::ValueB};
    for (std::size_t index = 0; index < valueCursors.size(); ++index) {
        if (const auto point = toView(cursorChannel(), startOf(shownSettings, shownView), valueCursors[index])) {
            check(valueTargets[index], std::abs(position.y() - point->y()));
        }
    }
    return target;
}

}
