#pragma once

#include <zener/session/ISession.hpp>

#include <QRectF>
#include <QWidget>

class QPainter;

namespace zener::ui {

class SpectrumPlot : public QWidget {
    Q_OBJECT

public:
    explicit SpectrumPlot(QWidget* parent = nullptr);

    void setSpectra(const session::ChannelSpectra& spectra, double sampleRate);
    QRectF plotArea() const;
    void draw(QPainter& painter) const;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    session::ChannelSpectra shownSpectra{};
    double shownSampleRate{};
};

}
