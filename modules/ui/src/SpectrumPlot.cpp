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
constexpr QColor bezelDarkColor(0x10, 0x14, 0x18);
constexpr QColor bezelLightColor(0x32, 0x3b, 0x45);
constexpr QColor gridColor(0x26, 0x30, 0x38);
constexpr QColor inkColor(0x9a, 0xa6, 0xb2);
constexpr std::array<QColor, 2> channelColors{QColor(0x5b, 0x9b, 0xd5), QColor(0xd1, 0x94, 0x4c)};
constexpr QMarginsF plotMargins(68, 12, 24, 24);
constexpr int divisions = 4;
constexpr double decibelFloor = -120.0;
constexpr double decibelStep = 20.0;

double toDecibels(double amplitude)
{
    if (!std::isfinite(amplitude) || amplitude <= 0.0) {
        return decibelFloor;
    }
    return std::max(decibelFloor, 20.0 * std::log10(amplitude));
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

QString SpectrumPlot::formatMagnitude(double amplitude, const QString& unit) const
{
    if (currentScale == Scale::Decibels) {
        auto db = toDecibels(amplitude);
        if (std::abs(db) < 0.05) {
            db = 0.0;
        }
        return QString::number(db, 'f', 1) + " dB";
    }
    return engineeringText(amplitude, unit);
}

QPointF SpectrumPlot::toView(double frequency, double amplitude) const
{
    const auto area = plotArea();
    const auto nyquist = shownSampleRate > 0.0 ? shownSampleRate / 2.0 : 1.0;
    const auto x = area.left() + area.width() * std::clamp(frequency / nyquist, 0.0, 1.0);
    return {x, amplitudeY(area, amplitude, linearTop(), decibelTop())};
}

QRectF SpectrumPlot::plotArea() const
{
    return QRectF(rect()).marginsRemoved(plotMargins);
}

double SpectrumPlot::peakAmplitude() const
{
    double highest = 0.0;
    for (const auto& spectrum : shownSpectra) {
        if (spectrum && !spectrum->amplitudes.empty()) {
            const auto from = spectrum->amplitudes.size() > 1 ? spectrum->amplitudes.begin() + 1
                                                              : spectrum->amplitudes.begin();
            highest = std::max(highest, *std::max_element(from, spectrum->amplitudes.end()));
        }
    }
    return highest;
}

double SpectrumPlot::linearTop() const
{
    const auto highest = peakAmplitude();
    return highest > 0.0 ? highest * 1.1 : 1.0;
}

double SpectrumPlot::decibelTop() const
{
    const auto highest = peakAmplitude();
    if (highest <= 0.0) {
        return 0.0;
    }
    const auto rounded = std::ceil(toDecibels(highest) / decibelStep) * decibelStep;
    return std::max(0.0, rounded);
}

double SpectrumPlot::amplitudeY(const QRectF& area, double amplitude, double linearMax, double topDb) const
{
    if (currentScale == Scale::Decibels) {
        const auto span = std::max(decibelStep, topDb - decibelFloor);
        const auto db = std::clamp(toDecibels(amplitude), decibelFloor, topDb);
        const auto fraction = (db - decibelFloor) / span;
        return area.bottom() - area.height() * fraction;
    }
    const auto fraction = std::clamp(amplitude / linearMax, 0.0, 1.0);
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
    const auto nyquist = shownSampleRate > 0.0 ? shownSampleRate / 2.0 : 1.0;
    const auto linearMax = linearTop();
    const auto topDb = decibelTop();
    for (int index = 0; index <= divisions; ++index) {
        const auto x = area.left() + area.width() * index / divisions;
        const auto y = area.bottom() - area.height() * index / divisions;
        painter.setPen(gridColor);
        painter.drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()));
        painter.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
        painter.setPen(inkColor);
        painter.drawText(QRectF(x - 35, area.bottom() + 2, 70, 18), Qt::AlignCenter,
                         engineeringText(nyquist * index / divisions, "Hz"));
        const auto yText = currentScale == Scale::Decibels
                               ? QString::number(decibelFloor + (topDb - decibelFloor) * index / divisions, 'f', 0) +
                                     " dB"
                               : engineeringText(linearMax * index / divisions, "V");
        painter.drawText(QRectF(0, y - 9, area.left() - 6, 18), Qt::AlignRight | Qt::AlignVCenter, yText);
    }
    painter.setPen(QPen(bezelDarkColor, 1.5));
    painter.drawLine(area.topLeft(), area.topRight());
    painter.drawLine(area.topLeft(), area.bottomLeft());
    painter.setPen(QPen(bezelLightColor, 1.0));
    painter.drawLine(area.bottomLeft(), area.bottomRight());
    painter.drawLine(area.topRight(), area.bottomRight());
    painter.save();
    painter.setClipRect(area);
    const auto width = std::max(1, static_cast<int>(area.width()));
    for (std::size_t channel = 0; channel < shownSpectra.size(); ++channel) {
        if (!shownSpectra[channel] || shownSpectra[channel]->amplitudes.empty()) {
            continue;
        }
        const auto& bins = shownSpectra[channel]->amplitudes;
        const auto binStep = shownSpectra[channel]->resolution;
        painter.setPen(QPen(channelColors[channel], 1.5));
        std::vector<double> bucketPeak(static_cast<std::size_t>(width), -1.0);
        for (std::size_t index = 1; index < bins.size(); ++index) {
            const auto frequency = static_cast<double>(index) * binStep;
            const auto column = static_cast<int>(std::floor((frequency / nyquist) * width));
            if (column >= 0 && column < width) {
                bucketPeak[static_cast<std::size_t>(column)] =
                    std::max(bucketPeak[static_cast<std::size_t>(column)], bins[index]);
            }
        }
        QPolygonF line;
        for (int column = 0; column < width; ++column) {
            const auto amplitude = bucketPeak[static_cast<std::size_t>(column)];
            if (amplitude >= 0.0) {
                line.append({area.left() + column + 0.5, amplitudeY(area, amplitude, linearMax, topDb)});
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
