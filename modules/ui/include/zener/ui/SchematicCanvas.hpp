#pragma once

#include <zener/contracts/CircuitNets.hpp>
#include <zener/contracts/Formats.hpp>
#include <zener/session/ISession.hpp>

#include <QOpenGLWidget>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QTransform>

#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

class QDragEnterEvent;
class QDragLeaveEvent;
class QDragMoveEvent;
class QDropEvent;
class QEnterEvent;
class QEvent;
class QPainter;

namespace zener::ui {

class SchematicCanvas : public QOpenGLWidget {
    Q_OBJECT

public:
    enum class ProbeKind {
        Voltage,
        Current,
    };

    explicit SchematicCanvas(QWidget* parent = nullptr);

    void setCircuit(contracts::Circuit circuit, contracts::CircuitNets nets);
    void setCurrentMeasurableComponents(std::set<std::string> componentIds);
    void setSimulation(session::SimulationView simulation);
    void setOverloads(std::vector<session::Overload> overloads);
    QString overloadText(const std::string& componentId) const;
    void startPlacement(std::string libraryId);
    void startProbePlacement(ProbeKind kind);
    std::set<std::string> selection() const;
    void draw(QPainter& painter) const;
    QPointF toView(contracts::Point point) const;

signals:
    void commandReady(const zener::contracts::Command& command);
    void editRequested(const std::string& componentId);
    void placementRejected(const QString& message);

protected:
    void paintGL() override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragMoveEvent(QDragMoveEvent* event) override;
    void dragLeaveEvent(QDragLeaveEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    struct Placement {
        std::string libraryId;
        std::int64_t rotation{};
    };
    struct DragPreview {
        std::string libraryId;
        QPointF viewPosition;
    };
    struct WireEnd {
        std::string wireId;
        bool isFirst{};
    };

    QTransform viewTransform() const;
    QPointF sceneAt(QPointF viewPosition) const;
    contracts::Point gridPointAt(QPointF viewPosition) const;
    bool isIdle() const;
    bool isSimulating() const;
    void cancelGestures();
    void toggleSwitch(const std::string& id);
    void operateSelectedSwitches();
    bool startOperation(const QMouseEvent& event);
    void finishOperation();
    bool finishMouseOperation();
    bool isHeld(const std::string& id) const;
    void holdButton(const std::string& id, std::set<std::string>& held);
    void releaseButtons(std::set<std::string>& held);
    void moveWiperTo(QPointF viewPosition);
    bool stepSelectedWipers(double step);
    void setWiper(const std::string& id, double position);
    double shownWiper(const std::string& id) const;
    bool isOfType(const std::string& id, std::string_view libraryId) const;
    std::optional<QRectF> selectionBox() const;
    contracts::Point dragOffset() const;
    void startDrag();
    void moveSelection();
    std::optional<std::string> wireToGrabAt(QPointF viewPosition) const;
    std::optional<WireEnd> selectedWireEndAt(contracts::Point point) const;
    std::vector<contracts::Point> pathToDraggedEnd() const;
    void moveWireEnd();
    contracts::Circuit circuitWithDraggedReference() const;
    void moveReference();
    void deleteSelection();
    void requestEditionAt(QPointF viewPosition);
    void drawPreview(QPainter& painter) const;
    void clickAt(QPointF viewPosition, bool addToSelection);
    void operateAt(QPointF viewPosition);
    void selectAt(QPointF viewPosition);
    std::optional<std::string> selectableAt(QPointF viewPosition) const;
    void toggleAt(QPointF viewPosition);
    void selectInside(const QRectF& box, bool addToSelection);
    void placeAt(contracts::Point point);
    void placeProbeAt(QPointF viewPosition);
    void moveDraggedProbe();
    void addWirePoint(contracts::Point point);
    void finishWire();
    void updateOverloadToolTip();

    contracts::Circuit shownCircuit;
    contracts::CircuitNets shownNets;
    std::optional<std::set<std::string>> currentMeasurableComponents;
    session::SimulationView shownSimulation;
    std::vector<session::Overload> shownOverloads;
    std::optional<Placement> placement;
    std::optional<ProbeKind> probePlacement;
    std::optional<DragPreview> dragPreview;
    std::vector<contracts::Point> wirePoints;
    std::set<std::string> selected;
    std::set<std::string> buttonsHeldWithMouse;
    std::set<std::string> buttonsHeldWithKeyboard;
    std::optional<std::string> draggedWiper;
    std::optional<std::string> draggedReference;
    std::optional<std::string> draggedProbe;
    std::optional<WireEnd> draggedWireEnd;
    std::optional<QPointF> mouse;
    std::optional<QPointF> pressed;
    std::optional<QPointF> grabbed;
    bool dragging = false;
    bool pointerInside = false;
    double zoom = 1;
    QPointF movement;
};

}
