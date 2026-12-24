#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/instruments/Oscilloscope.hpp>

#include <QPointF>
#include <QRectF>
#include <QString>
#include <QWidget>

#include <array>
#include <cstddef>
#include <optional>

class QPainter;

namespace zener::ui {

class OscilloscopeScreen : public QWidget {
    Q_OBJECT

public:
    explicit OscilloscopeScreen(QWidget* parent = nullptr);

    void setSettings(const contracts::OscilloscopeSettings& settings);
    void setView(const instruments::OscilloscopeView& view);
    void setCursorsVisible(bool visible);
    bool cursorsVisible() const;
    QRectF plotArea() const;
    std::optional<QPointF> toView(std::size_t channel, double time, double value) const;
    QString cursorReadoutText() const;
    void draw(QPainter& painter) const;

signals:
    void cursorsChanged();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    enum class DragTarget { None, TimeA, TimeB, ValueA, ValueB };

    void ensureCursorsInitialized();
    void drawGrid(QPainter& painter, const QRectF& area) const;
    void drawTrigger(QPainter& painter, const QRectF& area) const;
    void drawChannel(QPainter& painter, const QRectF& area, std::size_t channel) const;
    void drawCursors(QPainter& painter, const QRectF& area) const;
    double cursorX(double timeCursor) const;
    DragTarget cursorAt(QPointF position) const;

    contracts::OscilloscopeSettings shownSettings{};
    instruments::OscilloscopeView shownView{};
    bool showCursors{false};
    bool cursorsInitialized{false};
    std::array<double, 2> timeCursors{0.25, 0.75};
    std::array<double, 2> valueCursors{};
    DragTarget dragging{DragTarget::None};
};

}
