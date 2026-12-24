#include <zener/ui/SpectrumPlot.hpp>

#include "EngineeringText.hpp"

#include <QColor>
#include <QMarginsF>
#include <QPainter>
#include <QPen>
#include <QPolygonF>

#include <algorithm>
#include <cmath>

namespace zener::ui {

namespace {

constexpr QColor backgroundColor(0xf5, 0xf4, 0xef);
constexpr QColor gridColor(0xdc, 0xdb, 0xd3);
constexpr QColor inkColor(0x2f, 0x34, 0x3b);
constexpr std::array<QColor, 2> channelColors{QColor(0x2b, 0x6c, 0xb0), QColor(0xb8, 0x4a, 0x14)};
constexpr QMarginsF plotMargins(56, 12, 16, 24);
constexpr int divisions = 4;

}

SpectrumPlot::SpectrumPlot(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(420, 140);
}

void SpectrumPlot::setSpectra(const session::ChannelSpectra& spectra, double sampleRate)
{
    shownSpectra = spectra;
    shownSampleRate = sampleRate;
    update();
}

QRectF SpectrumPlot::plotArea() const
{
    return QRectF(rect()).marginsRemoved(plotMargins);
}

void SpectrumPlot::draw(QPainter& painter) const
{
    const auto area = plotArea();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), backgroundColor);
    const auto nyquist = shownSampleRate > 0.0 ? shownSampleRate / 2.0 : 1.0;
    double highest = 0.0;
    for (const auto& spectrum : shownSpectra) {
        if (spectrum && !spectrum->amplitudes.empty()) {
            const auto from = spectrum->amplitudes.size() > 1 ? spectrum->amplitudes.begin() + 1
                                                              : spectrum->amplitudes.begin();
            highest = std::max(highest, *std::max_element(from, spectrum->amplitudes.end()));
        }
    }
    const auto scale = highest > 0.0 ? highest * 1.1 : 1.0;
    for (int index = 0; index <= divisions; ++index) {
        const auto x = area.left() + area.width() * index / divisions;
        const auto y = area.bottom() - area.height() * index / divisions;
        painter.setPen(gridColor);
        painter.drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()));
        painter.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
        painter.setPen(inkColor);
        painter.drawText(QRectF(x - 35, area.bottom() + 2, 70, 18), Qt::AlignCenter,
                         engineeringText(nyquist * index / divisions, "Hz"));
        painter.drawText(QRectF(0, y - 9, area.left() - 6, 18), Qt::AlignRight | Qt::AlignVCenter,
                         engineeringText(scale * index / divisions, "V"));
    }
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
                line.append({area.left() + column + 0.5, area.bottom() - area.height() * amplitude / scale});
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
