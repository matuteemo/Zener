#pragma once

#include <zener/calc/SpectrumView.hpp>
#include <zener/instruments/SpectrumLimits.hpp>
#include <zener/session/ISession.hpp>

#include <QPointF>
#include <QRectF>
#include <QString>
#include <QWidget>

#include <array>

class QPainter;

namespace zener::ui {

class SpectrumPlot : public QWidget {
    Q_OBJECT

public:
    enum class Scale { Linear, Decibels };

    explicit SpectrumPlot(QWidget* parent = nullptr);

    void setSpectra(const session::ChannelSpectra& spectra, double sampleRate);
    void setScale(Scale newScale);
    Scale scale() const;
    void setSides(calc::Sides newSides);
    calc::Sides sides() const;
    void setMagnitude(calc::Magnitude newMagnitude);
    calc::Magnitude magnitude() const;
    void setChannelUnits(const std::array<QString, instruments::oscilloscopeChannels>& units);
    void setLimits(const instruments::SpectrumLimits& limits);
    QString verticalAxisUnit() const;
    QString nyquistText() const;
    QString formatMagnitude(double amplitude, const QString& unit) const;
    QPointF toView(double frequency, double amplitude) const;
    QRectF plotArea() const;
    void draw(QPainter& painter) const;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void rebuildViews();
    double halfRate() const;
    double peakValue() const;
    double linearTop() const;
    double decibelTop() const;
    double valueY(const QRectF& area, double value, double linearMax, double topDb) const;
    QString unitLabel(const QString& baseUnit) const;

    session::ChannelSpectra shownSpectra{};
    std::array<calc::SpectrumView, instruments::oscilloscopeChannels> shownViews{};
    std::array<QString, instruments::oscilloscopeChannels> units{"V", "V"};
    instruments::SpectrumLimits shownLimits{};
    double shownSampleRate{};
    Scale currentScale{Scale::Linear};
    calc::Sides currentSides{calc::Sides::One};
    calc::Magnitude currentMagnitude{calc::Magnitude::Amplitude};
};

}
