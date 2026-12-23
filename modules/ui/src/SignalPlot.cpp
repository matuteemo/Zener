#include <zener/ui/SignalPlot.hpp>

#include "EngineeringText.hpp"

#include <QColor>
#include <QMarginsF>
#include <QPainter>
#include <QPen>
#include <QPolygonF>

#include <algorithm>
#include <cmath>
#include <utility>

namespace zener::ui {

namespace {

constexpr QColor backgroundColor(0xf5, 0xf4, 0xef);
constexpr QColor gridColor(0xdc, 0xdb, 0xd3);
constexpr QColor inkColor(0x2f, 0x34, 0x3b);
constexpr QColor traceColor(0x2b, 0x6c, 0xb0);
constexpr QMarginsF plotMargins(76, 28, 16, 26);
constexpr double windowSeconds = 5;
constexpr double timeTolerance = 1e-9;
constexpr double rangePadding = 0.1;
constexpr double constantRatio = 1e-6;
constexpr double smallestVariation = 1e-12;
constexpr double smallestHalfRange = 1e-3;
constexpr double valueDivisions = 5;
constexpr double traceWidth = 2;

double roundStep(double span)
{
    const auto rough = span / valueDivisions;
    const auto power = std::pow(10, std::floor(std::log10(rough)));
    for (const double multiple : {1.0, 2.0, 5.0}) {
        if (rough <= multiple * power) {
            return multiple * power;
        }
    }
    return 10 * power;
}

}

SignalPlot::SignalPlot(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(320, 180);
}

void SignalPlot::setSignal(QString label, QString unit)
{
    shownLabel = std::move(label);
    shownUnit = std::move(unit);
    update();
}

void SignalPlot::setSamples(std::vector<session::Sample> samples)
{
    shownSamples = std::move(samples);
    range = rangeOf(shownSamples);
    update();
}

const std::vector<session::Sample>& SignalPlot::samples() const
{
    return shownSamples;
}

QString SignalPlot::readoutText() const
{
    return shownSamples.empty() ? QString() : engineeringText(shownSamples.back().value, shownUnit);
}

QRectF SignalPlot::plotArea() const
{
    return QRectF(rect()).marginsRemoved(plotMargins);
}

std::optional<QPointF> SignalPlot::toView(session::Sample sample) const
{
    const auto elapsed = sample.time - windowStart();
    if (shownSamples.empty() || elapsed < -timeTolerance || elapsed > windowSeconds + timeTolerance) {
        return std::nullopt;
    }
    return placeOf(sample);
}

void SignalPlot::draw(QPainter& painter) const
{
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), backgroundColor);
    drawTimeAxis(painter);
    drawValueAxis(painter);
    drawTrace(painter);
    drawTexts(painter);
}

void SignalPlot::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    draw(painter);
}

SignalPlot::Range SignalPlot::rangeOf(const std::vector<session::Sample>& samples)
{
    if (samples.empty()) {
        return {};
    }
    const auto [lowest, highest] = std::ranges::minmax_element(samples, {}, &session::Sample::value);
    const auto low = lowest->value;
    const auto high = highest->value;
    const auto scale = std::max(std::abs(low), std::abs(high));
    if (high - low <= std::max(constantRatio * scale, smallestVariation)) {
        const auto middle = (low + high) / 2;
        const auto half = std::max(rangePadding * scale, smallestHalfRange);
        return {.low = middle - half, .high = middle + half};
    }
    const auto padding = rangePadding * (high - low);
    return {.low = low - padding, .high = high + padding};
}

double SignalPlot::windowStart() const
{
    return shownSamples.empty() ? 0 : std::max(0.0, shownSamples.back().time - windowSeconds);
}

QPointF SignalPlot::placeOf(session::Sample sample) const
{
    const auto area = plotArea();
    return {area.left() + area.width() * (sample.time - windowStart()) / windowSeconds,
            area.bottom() - area.height() * (sample.value - range.low) / (range.high - range.low)};
}

void SignalPlot::drawTimeAxis(QPainter& painter) const
{
    const auto area = plotArea();
    const auto start = windowStart();
    for (double second = std::ceil(start); second <= start + windowSeconds; ++second) {
        const auto x = placeOf({.time = second}).x();
        painter.setPen(gridColor);
        painter.drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()));
        painter.setPen(inkColor);
        painter.drawText(QRectF(x - 30, area.bottom() + 4, 60, 18), Qt::AlignCenter,
                         QString::number(second, 'f', 0) + " s");
    }
}

void SignalPlot::drawValueAxis(QPainter& painter) const
{
    const auto area = plotArea();
    const auto step = roundStep(range.high - range.low);
    const auto [factor, symbol] = prefixOf(std::max(std::abs(range.low), std::abs(range.high)));
    const auto decimals = std::max(0, static_cast<int>(std::ceil(-std::log10(step / factor) - timeTolerance)));
    const auto last = std::floor(range.high / step);
    for (double division = std::ceil(range.low / step); division <= last; ++division) {
        const auto value = division * step;
        const auto y = placeOf({.time = windowStart(), .value = value}).y();
        painter.setPen(gridColor);
        painter.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
        if (!shownSamples.empty()) {
            painter.setPen(inkColor);
            painter.drawText(QRectF(0, y - 9, area.left() - 6, 18), Qt::AlignRight | Qt::AlignVCenter,
                             QString::number(value / factor, 'f', decimals) + " " + symbol + shownUnit);
        }
    }
}

void SignalPlot::drawTrace(QPainter& painter) const
{
    QPolygonF trace;
    trace.reserve(static_cast<qsizetype>(shownSamples.size()));
    for (const auto& sample : shownSamples) {
        trace.append(placeOf(sample));
    }
    painter.save();
    painter.setClipRect(plotArea());
    painter.setPen(QPen(traceColor, traceWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPolyline(trace);
    painter.restore();
}

void SignalPlot::drawTexts(QPainter& painter) const
{
    const auto area = plotArea();
    const QRectF heading(area.left(), 4, area.width(), 20);
    painter.setPen(inkColor);
    painter.drawText(heading, Qt::AlignLeft | Qt::AlignVCenter, shownLabel);
    painter.drawText(heading, Qt::AlignRight | Qt::AlignVCenter, readoutText());
    if (shownSamples.empty()) {
        painter.drawText(area, Qt::AlignCenter, shownLabel.isEmpty() ? "Choose a signal" : "No samples");
    }
}

}
