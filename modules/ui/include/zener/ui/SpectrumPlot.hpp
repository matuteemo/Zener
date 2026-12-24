#pragma once

#include <zener/session/ISession.hpp>

#include <QPointF>
#include <QRectF>
#include <QString>
#include <QWidget>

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
    QString formatMagnitude(double amplitude, const QString& unit) const;
    QPointF toView(double frequency, double amplitude) const;
    QRectF plotArea() const;
    void draw(QPainter& painter) const;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    double peakAmplitude() const;
    double linearTop() const;
    double decibelTop() const;
    double amplitudeY(const QRectF& area, double amplitude, double linearMax, double topDb) const;

    session::ChannelSpectra shownSpectra{};
    double shownSampleRate{};
    Scale currentScale{Scale::Linear};
};

}
