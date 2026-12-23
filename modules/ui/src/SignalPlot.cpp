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
constexpr QColor comparisonColor(0xb8, 0x4a, 0x14);
constexpr QMarginsF plotMargins(76, 28, 16, 26);
constexpr double headingHeight = 20;
constexpr double headingGap = 8;
constexpr double rightAxisWidth = 60;
constexpr double markLength = 5;
constexpr double windowSeconds = 5;
constexpr double timeTolerance = 1e-9;
constexpr double rangePadding = 0.1;
constexpr double constantRatio = 1e-6;
constexpr double smallestVariation = 1e-12;
constexpr double smallestHalfRange = 1e-3;
constexpr double valueDivisions = 5;
constexpr double traceWidth = 2;

void drawHeading(QPainter& painter, const QRectF& area, const QString& label, const QString& value)
{
    const QFontMetricsF metrics(painter.font(), painter.device());
    const auto free = area.width() - metrics.horizontalAdvance(value) - headingGap;
    painter.drawText(area, Qt::AlignLeft | Qt::AlignVCenter, metrics.elidedText(label, Qt::ElideRight, free));
    painter.drawText(area, Qt::AlignRight | Qt::AlignVCenter, value);
}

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
    shown.label = std::move(label);
    shown.unit = std::move(unit);
    updateRanges();
}

void SignalPlot::setSamples(std::vector<session::Sample> samples)
{
    shown.samples = std::move(samples);
    updateRanges();
}

const std::vector<session::Sample>& SignalPlot::samples() const
{
    return shown.samples;
}

QString SignalPlot::readoutText() const
{
    return readoutOf(shown);
}

void SignalPlot::setComparison(QString label, QString unit)
{
    compared.label = std::move(label);
    compared.unit = std::move(unit);
    updateRanges();
}

void SignalPlot::setComparisonSamples(std::vector<session::Sample> samples)
{
    compared.samples = std::move(samples);
    updateRanges();
}

const std::vector<session::Sample>& SignalPlot::comparisonSamples() const
{
    return compared.samples;
}

QString SignalPlot::comparisonReadoutText() const
{
    return readoutOf(compared);
}

QRectF SignalPlot::plotArea() const
{
    auto margins = plotMargins;
    if (isComparing()) {
        margins.setTop(margins.top() + headingHeight);
        margins.setRight(margins.right() + (compared.unit == shown.unit ? 0 : rightAxisWidth));
    }
    return QRectF(rect()).marginsRemoved(margins);
}

std::optional<QPointF> SignalPlot::toView(session::Sample sample) const
{
    return toView(sample, shown);
}

std::optional<QPointF> SignalPlot::comparisonToView(session::Sample sample) const
{
    return toView(sample, compared);
}

std::optional<QPointF> SignalPlot::toView(session::Sample sample, const Trace& trace) const
{
    const auto elapsed = sample.time - windowStart();
    if (trace.samples.empty() || elapsed < -timeTolerance || elapsed > windowSeconds + timeTolerance) {
        return std::nullopt;
    }
    return placeOf(sample, trace.range);
}

void SignalPlot::draw(QPainter& painter) const
{
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), backgroundColor);
    drawTimeAxis(painter);
    drawValueAxis(painter, shown, false);
    if (isComparing() && compared.unit != shown.unit) {
        drawValueAxis(painter, compared, true);
    }
    drawTrace(painter, shown, traceColor, Qt::SolidLine);
    drawTrace(painter, compared, comparisonColor, Qt::DashLine);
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

QString SignalPlot::readoutOf(const Trace& trace)
{
    return trace.samples.empty() ? QString() : engineeringText(trace.samples.back().value, trace.unit);
}

bool SignalPlot::isComparing() const
{
    return !compared.label.isEmpty();
}

void SignalPlot::updateRanges()
{
    if (isComparing() && compared.unit == shown.unit) {
        auto all = shown.samples;
        all.insert(all.end(), compared.samples.begin(), compared.samples.end());
        shown.range = compared.range = rangeOf(all);
    } else {
        shown.range = rangeOf(shown.samples);
        compared.range = rangeOf(compared.samples);
    }
    update();
}

double SignalPlot::windowStart() const
{
    double latest = 0;
    for (const auto* trace : {&shown, &compared}) {
        if (!trace->samples.empty()) {
            latest = std::max(latest, trace->samples.back().time);
        }
    }
    return std::max(0.0, latest - windowSeconds);
}

QPointF SignalPlot::placeOf(session::Sample sample, const Range& range) const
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
        const auto x = placeOf({.time = second}, shown.range).x();
        painter.setPen(gridColor);
        painter.drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()));
        painter.setPen(inkColor);
        painter.drawText(QRectF(x - 30, area.bottom() + 4, 60, 18), Qt::AlignCenter,
                         QString::number(second, 'f', 0) + " s");
    }
}

void SignalPlot::drawValueAxis(QPainter& painter, const Trace& trace, bool isOnTheRight) const
{
    const auto area = plotArea();
    const auto& range = trace.range;
    const auto step = roundStep(range.high - range.low);
    const auto [factor, symbol] = prefixOf(std::max(std::abs(range.low), std::abs(range.high)));
    const auto decimals = std::max(0, static_cast<int>(std::ceil(-std::log10(step / factor) - timeTolerance)));
    const auto last = std::floor(range.high / step);
    const bool isShared = isComparing() && compared.unit == shown.unit;
    const bool hasValues = !trace.samples.empty() || (isShared && !compared.samples.empty());
    for (double division = std::ceil(range.low / step); division <= last; ++division) {
        const auto value = division * step;
        const auto y = placeOf({.time = windowStart(), .value = value}, range).y();
        const auto text = QString::number(value / factor, 'f', decimals) + " " + symbol + trace.unit;
        painter.setPen(isOnTheRight ? comparisonColor : gridColor);
        painter.drawLine(QPointF(isOnTheRight ? area.right() - markLength : area.left(), y),
                         QPointF(area.right(), y));
        if (!hasValues) {
            continue;
        }
        if (isOnTheRight) {
            painter.drawText(QRectF(area.right() + 6, y - 9, rect().right() - area.right() - 6, 18),
                             Qt::AlignLeft | Qt::AlignVCenter, text);
        } else {
            painter.setPen(inkColor);
            painter.drawText(QRectF(0, y - 9, area.left() - 6, 18), Qt::AlignRight | Qt::AlignVCenter, text);
        }
    }
}

void SignalPlot::drawTrace(QPainter& painter, const Trace& trace, const QColor& color, Qt::PenStyle style) const
{
    QPolygonF line;
    line.reserve(static_cast<qsizetype>(trace.samples.size()));
    for (const auto& sample : trace.samples) {
        line.append(placeOf(sample, trace.range));
    }
    painter.save();
    painter.setClipRect(plotArea());
    painter.setPen(QPen(color, traceWidth, style, Qt::FlatCap, Qt::RoundJoin));
    painter.drawPolyline(line);
    painter.restore();
}

void SignalPlot::drawTexts(QPainter& painter) const
{
    const auto area = plotArea();
    const QRectF heading(area.left(), 4, area.width(), headingHeight);
    painter.setPen(isComparing() ? traceColor : inkColor);
    drawHeading(painter, heading, shown.label, readoutText());
    if (isComparing()) {
        painter.setPen(comparisonColor);
        drawHeading(painter, heading.translated(0, headingHeight), compared.label, comparisonReadoutText());
    }
    if (shown.samples.empty() && compared.samples.empty()) {
        painter.setPen(inkColor);
        painter.drawText(area, Qt::AlignCenter, shown.label.isEmpty() ? "Choose a signal" : "No samples");
    }
}

}
