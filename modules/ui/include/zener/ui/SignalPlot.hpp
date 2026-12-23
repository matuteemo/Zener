#pragma once

#include <zener/session/ISession.hpp>

#include <QColor>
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
    void setComparison(QString label, QString unit);
    void setComparisonSamples(std::vector<session::Sample> samples);
    const std::vector<session::Sample>& comparisonSamples() const;
    QString comparisonReadoutText() const;
    std::optional<QPointF> comparisonToView(session::Sample sample) const;
    void draw(QPainter& painter) const;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    struct Range {
        double low{-1};
        double high{1};
    };

    struct Trace {
        QString label;
        QString unit;
        std::vector<session::Sample> samples;
        Range range;
    };

    static Range rangeOf(const std::vector<session::Sample>& samples);
    static QString readoutOf(const Trace& trace);
    bool isComparing() const;
    void updateRanges();
    double windowStart() const;
    std::optional<QPointF> toView(session::Sample sample, const Trace& trace) const;
    QPointF placeOf(session::Sample sample, const Range& range) const;
    void drawTimeAxis(QPainter& painter) const;
    void drawValueAxis(QPainter& painter, const Trace& trace, bool isOnTheRight) const;
    void drawTrace(QPainter& painter, const Trace& trace, const QColor& color, Qt::PenStyle style) const;
    void drawTexts(QPainter& painter) const;

    Trace shown;
    Trace compared;
};

}
