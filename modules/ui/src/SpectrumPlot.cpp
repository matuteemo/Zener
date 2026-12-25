#include <zener/ui/SpectrumPlot.hpp>

#include "EngineeringText.hpp"

#include <QColor>
#include <QFontDatabase>
#include <QMarginsF>
#include <QPainter>
#include <QPen>
#include <QPolygonF>

#include <algorithm>
#include <cmath>

namespace zener::ui {

namespace {

constexpr QColor chassisColor(0x22, 0x25, 0x29);
constexpr QColor backgroundColor(0x18, 0x1b, 0x1f);
constexpr QColor invalidRegionColor(0x9a, 0x6b, 0x45, 42);
constexpr QColor validMarkerColor(0xb0, 0x8b, 0x52);
constexpr QColor bezelDarkColor(0x10, 0x14, 0x18);
constexpr QColor bezelLightColor(0x32, 0x3b, 0x45);
constexpr QColor gridColor(0x26, 0x30, 0x38);
constexpr QColor centerAxisColor(0x3a, 0x46, 0x52);
constexpr QColor inkColor(0x9a, 0xa6, 0xb2);
constexpr std::array<QColor, 2> channelColors{QColor(0x5b, 0x9b, 0xd5), QColor(0xd1, 0x94, 0x4c)};
constexpr QMarginsF plotMargins(68, 22, 24, 24);
constexpr int divisions = 4;
constexpr double decibelFloor = -120.0;
constexpr double decibelStep = 20.0;
constexpr double smallestShown = 1e-12;
constexpr int powerDigits = 4;

QString powerText(double value, const QString& unit)
{
    const auto shown = std::abs(value) < smallestShown ? 0.0 : value;
    return QString::number(shown, 'g', powerDigits) + " " + unit;
}

}

SpectrumPlot::SpectrumPlot(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(420, 220);
}

void SpectrumPlot::setSpectra(const session::ChannelSpectra& spectra, double sampleRate)
{
    shownSpectra = spectra;
    shownSampleRate = sampleRate;
    rebuildViews();
    update();
}

void SpectrumPlot::setScale(Scale newScale)
{
    if (currentScale == newScale) {
        return;
    }
    currentScale = newScale;
    update();
}

SpectrumPlot::Scale SpectrumPlot::scale() const
{
    return currentScale;
}

void SpectrumPlot::setSides(calc::Sides newSides)
{
    if (currentSides == newSides) {
        return;
    }
    currentSides = newSides;
    rebuildViews();
    update();
}

calc::Sides SpectrumPlot::sides() const
{
    return currentSides;
}

void SpectrumPlot::setMagnitude(calc::Magnitude newMagnitude)
{
    if (currentMagnitude == newMagnitude) {
        return;
    }
    currentMagnitude = newMagnitude;
    rebuildViews();
    update();
}

calc::Magnitude SpectrumPlot::magnitude() const
{
    return currentMagnitude;
}

void SpectrumPlot::setChannelUnits(const std::array<QString, instruments::oscilloscopeChannels>& newUnits)
{
    if (units == newUnits) {
        return;
    }
    units = newUnits;
    update();
}

void SpectrumPlot::setLimits(const instruments::SpectrumLimits& limits)
{
    if (shownLimits == limits) {
        return;
    }
    shownLimits = limits;
    update();
}

QString SpectrumPlot::unitLabel(const QString& baseUnit) const
{
    if (currentScale == Scale::Decibels) {
        return currentMagnitude == calc::Magnitude::Power ? "dB" + baseUnit : "dB" + baseUnit + "p";
    }
    return currentMagnitude == calc::Magnitude::Power ? baseUnit + "²" : baseUnit;
}

QString SpectrumPlot::verticalAxisUnit() const
{
    const auto first = unitLabel(units[0]);
    const auto second = unitLabel(units[1]);
    return first == second ? first : first + " / " + second;
}

QString SpectrumPlot::nyquistText() const
{
    const auto limit = halfRate();
    const auto prefix = currentSides == calc::Sides::Two ? "Nyquist ±" : "Nyquist ";
    return prefix + engineeringText(limit, "Hz");
}

QString SpectrumPlot::formatMagnitude(double value, const QString& unit) const
{
    if (currentScale == Scale::Decibels) {
        auto db = calc::decibelsOf(value, currentMagnitude);
        if (std::abs(db) < 0.05) {
            db = 0.0;
        }
        return QString::number(db, 'f', 1) + " " + unitLabel(unit);
    }
    if (currentMagnitude == calc::Magnitude::Power) {
        return powerText(value, unitLabel(unit));
    }
    return engineeringText(value, unit);
}

QPointF SpectrumPlot::toView(double frequency, double value) const
{
    const auto area = plotArea();
    const auto limit = halfRate();
    const auto minFrequency = currentSides == calc::Sides::Two ? -limit : 0.0;
    const auto span = limit - minFrequency;
    const auto x = area.left() + area.width() * std::clamp((frequency - minFrequency) / span, 0.0, 1.0);
    return {x, valueY(area, value, linearTop(), decibelTop())};
}

QRectF SpectrumPlot::plotArea() const
{
    return QRectF(rect()).marginsRemoved(plotMargins);
}

void SpectrumPlot::rebuildViews()
{
    for (std::size_t channel = 0; channel < shownSpectra.size(); ++channel) {
        shownViews[channel] = shownSpectra[channel]
                                  ? calc::viewOf(*shownSpectra[channel], currentSides, currentMagnitude)
                                  : calc::SpectrumView{};
    }
}

double SpectrumPlot::halfRate() const
{
    if (shownLimits.halfRate > 0.0) {
        return shownLimits.halfRate;
    }
    return shownSampleRate > 0.0 ? shownSampleRate / 2.0 : 1.0;
}

double SpectrumPlot::peakValue() const
{
    double highest = 0.0;
    for (const auto& view : shownViews) {
        if (!view.lines.empty()) {
            highest = std::max(highest, *std::ranges::max_element(view.lines));
        }
    }
    return highest;
}

double SpectrumPlot::linearTop() const
{
    const auto highest = peakValue();
    return highest > 0.0 ? highest * 1.1 : 1.0;
}

double SpectrumPlot::decibelTop() const
{
    const auto highest = peakValue();
    if (highest <= 0.0) {
        return 0.0;
    }
    const auto rounded = std::ceil(calc::decibelsOf(highest, currentMagnitude) / decibelStep) * decibelStep;
    return std::max(0.0, rounded);
}

double SpectrumPlot::valueY(const QRectF& area, double value, double linearMax, double topDb) const
{
    if (currentScale == Scale::Decibels) {
        const auto span = std::max(decibelStep, topDb - decibelFloor);
        const auto db = std::clamp(calc::decibelsOf(value, currentMagnitude), decibelFloor, topDb);
        const auto fraction = (db - decibelFloor) / span;
        return area.bottom() - area.height() * fraction;
    }
    const auto fraction = std::clamp(value / linearMax, 0.0, 1.0);
    return area.bottom() - area.height() * fraction;
}

void SpectrumPlot::draw(QPainter& painter) const
{
    const auto area = plotArea();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), chassisColor);
    painter.fillRect(area, backgroundColor);
    auto monoFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    monoFont.setPointSizeF(8.0);
    painter.setFont(monoFont);
    const auto limit = halfRate();
    const auto minFrequency = currentSides == calc::Sides::Two ? -limit : 0.0;
    const auto span = limit - minFrequency;
    if (shownLimits.validUpTo && *shownLimits.validUpTo < limit) {
        const auto validX = area.left() + area.width() * std::clamp((*shownLimits.validUpTo - minFrequency) / span, 0.0, 1.0);
        painter.fillRect(QRectF(validX, area.top(), area.right() - validX, area.height()), invalidRegionColor);
        if (currentSides == calc::Sides::Two) {
            const auto negValidX = area.left() + area.width() * std::clamp((-*shownLimits.validUpTo - minFrequency) / span, 0.0, 1.0);
            painter.fillRect(QRectF(area.left(), area.top(), negValidX - area.left(), area.height()), invalidRegionColor);
        }
    }
    const auto linearMax = linearTop();
    const auto topDb = decibelTop();
    const bool mixedUnits = units[0] != units[1];
    for (int index = 0; index <= divisions; ++index) {
        const auto x = area.left() + area.width() * index / divisions;
        const auto y = area.bottom() - area.height() * index / divisions;
        const bool isCenterZero = currentSides == calc::Sides::Two && index * 2 == divisions;
        painter.setPen(isCenterZero ? centerAxisColor : gridColor);
        painter.drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()));
        painter.setPen(gridColor);
        painter.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
        painter.setPen(inkColor);
        const auto tickFrequency = minFrequency + span * index / divisions;
        painter.drawText(QRectF(x - 35, area.bottom() + 2, 70, 18), Qt::AlignCenter,
                         engineeringText(tickFrequency, "Hz"));
        QString yText;
        if (currentScale == Scale::Decibels) {
            yText = QString::number(decibelFloor + (topDb - decibelFloor) * index / divisions, 'f', 0);
        } else if (currentMagnitude == calc::Magnitude::Power) {
            yText = QString::number(linearMax * index / divisions, 'g', 3);
        } else {
            yText = engineeringText(linearMax * index / divisions, mixedUnits ? "" : units[0]);
        }
        painter.drawText(QRectF(0, y - 9, area.left() - 6, 18), Qt::AlignRight | Qt::AlignVCenter, yText);
    }
    if (shownLimits.validUpTo && *shownLimits.validUpTo < limit) {
        QPen markerPen(validMarkerColor, 1.0, Qt::DashLine);
        painter.setPen(markerPen);
        const auto validX = area.left() + area.width() * std::clamp((*shownLimits.validUpTo - minFrequency) / span, 0.0, 1.0);
        painter.drawLine(QPointF(validX, area.top()), QPointF(validX, area.bottom()));
        if (currentSides == calc::Sides::Two) {
            const auto negValidX = area.left() + area.width() * std::clamp((-*shownLimits.validUpTo - minFrequency) / span, 0.0, 1.0);
            painter.drawLine(QPointF(negValidX, area.top()), QPointF(negValidX, area.bottom()));
        }
    }
    painter.setPen(inkColor);
    painter.drawText(QRectF(4, 2, area.left() + 80, 18), Qt::AlignLeft | Qt::AlignVCenter, verticalAxisUnit());
    painter.drawText(QRectF(area.center().x(), 2, area.right() - area.center().x(), 18),
                     Qt::AlignRight | Qt::AlignVCenter, nyquistText());
    painter.setPen(QPen(bezelDarkColor, 1.5));
    painter.drawLine(area.topLeft(), area.topRight());
    painter.drawLine(area.topLeft(), area.bottomLeft());
    painter.setPen(QPen(bezelLightColor, 1.0));
    painter.drawLine(area.bottomLeft(), area.bottomRight());
    painter.drawLine(area.topRight(), area.bottomRight());
    painter.save();
    painter.setClipRect(area);
    const auto width = std::max(1, static_cast<int>(area.width()));
    for (std::size_t channel = 0; channel < shownViews.size(); ++channel) {
        const auto& view = shownViews[channel];
        if (view.lines.empty() || view.resolution <= 0.0) {
            continue;
        }
        painter.setPen(QPen(channelColors[channel], 1.5));
        std::vector<double> bucketPeak(static_cast<std::size_t>(width), -1.0);
        for (std::size_t index = 0; index < view.lines.size(); ++index) {
            const auto frequency = view.firstFrequency + static_cast<double>(index) * view.resolution;
            if (frequency < minFrequency || frequency > limit) {
                continue;
            }
            const auto column =
                std::clamp(static_cast<int>(std::floor(((frequency - minFrequency) / span) * width)), 0, width - 1);
            bucketPeak[static_cast<std::size_t>(column)] =
                std::max(bucketPeak[static_cast<std::size_t>(column)], view.lines[index]);
        }
        QPolygonF line;
        for (int column = 0; column < width; ++column) {
            const auto value = bucketPeak[static_cast<std::size_t>(column)];
            if (value >= 0.0) {
                line.append({area.left() + column + 0.5, valueY(area, value, linearMax, topDb)});
            }
        }
        painter.drawPolyline(line);
    }
    painter.restore();
}

void SpectrumPlot::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    draw(painter);
}

}
