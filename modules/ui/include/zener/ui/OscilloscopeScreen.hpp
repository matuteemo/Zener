#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/instruments/Oscilloscope.hpp>

#include <QElapsedTimer>
#include <QFont>
#include <QImage>
#include <QPointF>
#include <QRectF>
#include <QSize>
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
    void setChannelUnits(std::array<QString, instruments::oscilloscopeChannels> units);
    void setView(const instruments::OscilloscopeView& view);
    void setCursorsVisible(bool visible);
    bool cursorsVisible() const;
    void setStatsVisible(bool visible);
    bool statsVisible() const;
    void setChannelVisible(std::size_t channel, bool visible);
    void setDisplayHeld(bool held);
    bool displayHeld() const;
    void setStatsThrottleMilliseconds(int milliseconds);
    QString statsOverlayText(std::size_t channel) const;
    QRectF statsOverlayRect() const;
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

    struct CacheKey {
        QSize size{};
        double devicePixelRatio{};
        int verticalDivisions{};
        QString spanLabel{};
        double ch1VoltsPerDiv{};
        double ch2VoltsPerDiv{};
        QString ch1Unit{};
        QString ch2Unit{};
        std::array<bool, instruments::oscilloscopeChannels> visibleChannels{};

        bool operator==(const CacheKey&) const = default;
    };

    void ensureCursorsInitialized();
    void refreshDisplayedStats(bool force);
    void ensureGraticuleCache(double devicePixelRatio) const;
    void ensureOverlayCache(double devicePixelRatio) const;
    void drawStaticBackdrop(QPainter& painter, const QRectF& area) const;
    void drawGrid(QPainter& painter, const QRectF& area) const;
    void drawTrigger(QPainter& painter, const QRectF& area) const;
    void drawChannel(QPainter& painter, const QRectF& area, std::size_t channel) const;
    void drawCursors(QPainter& painter, const QRectF& area) const;
    void drawStatsOverlay(QPainter& painter) const;
    void drawHoldBadge(QPainter& painter, const QRectF& area) const;
    std::size_t cursorChannel() const;
    QString channelUnit(std::size_t index) const;
    double cursorX(double timeCursor) const;
    DragTarget cursorAt(QPointF position) const;

    contracts::OscilloscopeSettings shownSettings{};
    std::array<QString, instruments::oscilloscopeChannels> explicitUnits{};
    instruments::OscilloscopeView shownView{};
    std::array<std::optional<calc::Metrics>, instruments::oscilloscopeChannels> displayedMetrics{};
    std::array<QString, instruments::oscilloscopeChannels> displayedStatsText{};
    QElapsedTimer statsClock{};
    int statsThrottleMs{180};
    bool hasDisplayedStats{false};
    bool showCursors{false};
    bool showStats{true};
    std::array<bool, instruments::oscilloscopeChannels> visibleChannels{true, true};
    bool heldDisplay{false};
    bool cursorsInitialized{false};
    std::array<double, 2> timeCursors{0.25, 0.75};
    std::array<double, 2> valueCursors{};
    QFont footerFont{};
    QFont overlayFont{};
    QFont holdFont{};
    DragTarget dragging{DragTarget::None};
    mutable QImage graticuleCache{};
    mutable CacheKey graticuleKey{};
    mutable QImage overlayCache{};
    mutable QSize overlayCacheSize{};
    mutable double overlayCacheDpr{};
    mutable bool overlayCacheDirty{true};
};

}
