#pragma once

#include <zener/session/ISession.hpp>

#include <QPointF>
#include <QRectF>
#include <QString>
#include <QWidget>

#include <optional>
#include <vector>

class QPainter;

namespace zener::ui {

class SignalPlot : public QWidget {
    Q_OBJECT

public:
    explicit SignalPlot(QWidget* parent = nullptr);

    void setSignal(QString label, QString unit);
    void setSamples(std::vector<session::Sample> samples);
    const std::vector<session::Sample>& samples() const;
    QString readoutText() const;
    QRectF plotArea() const;
    std::optional<QPointF> toView(session::Sample sample) const;
    void draw(QPainter& painter) const;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    struct Range {
        double low{-1};
        double high{1};
    };

    static Range rangeOf(const std::vector<session::Sample>& samples);
    double windowStart() const;
    QPointF placeOf(session::Sample sample) const;
    void drawTimeAxis(QPainter& painter) const;
    void drawValueAxis(QPainter& painter) const;
    void drawTrace(QPainter& painter) const;
    void drawTexts(QPainter& painter) const;

    QString shownLabel;
    QString shownUnit;
    std::vector<session::Sample> shownSamples;
    Range range;
};

}
