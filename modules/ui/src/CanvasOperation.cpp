#include <zener/ui/SchematicCanvas.hpp>

#include "Grid.hpp"
#include "HitTest.hpp"

#include <QFocusEvent>
#include <QKeyEvent>
#include <QMouseEvent>

#include <algorithm>
#include <utility>

namespace zener::ui {

namespace {

constexpr double centeredWiper = 0.5;

}

void SchematicCanvas::toggleSwitch(const std::string& id)
{
    if (const auto shown = shownSimulation.switchClosed.find(id); shown != shownSimulation.switchClosed.end()) {
        emit commandReady(contracts::SetSwitch{.component_id = id, .closed = !shown->second});
    }
}

void SchematicCanvas::operateSelectedSwitches()
{
    const auto operated = selected;
    for (const auto& id : operated) {
        if (isOfType(id, "push_button")) {
            holdButton(id);
        } else {
            toggleSwitch(id);
        }
    }
}

void SchematicCanvas::operateAt(QPointF viewPosition)
{
    const auto component = componentAt(sceneAt(viewPosition), shownCircuit);
    if (component && shownSimulation.switchClosed.contains(*component)) {
        toggleSwitch(*component);
    } else {
        selectAt(viewPosition);
    }
}

bool SchematicCanvas::startOperation(const QMouseEvent& event)
{
    if (!isSimulating() || event.button() != Qt::LeftButton || event.modifiers().testFlag(Qt::ControlModifier)) {
        return false;
    }
    const auto component = componentAt(sceneAt(event.position()), shownCircuit);
    if (!component) {
        return false;
    }
    if (isOfType(*component, "push_button")) {
        holdButton(*component);
        return true;
    }
    if (isOfType(*component, "potentiometer")) {
        draggedWiper = component;
        moveWiperTo(event.position());
        return true;
    }
    return false;
}

bool SchematicCanvas::finishOperation()
{
    const bool wasOperating = draggedWiper || !heldButtons.empty();
    draggedWiper.reset();
    releaseButtons();
    return wasOperating;
}

void SchematicCanvas::holdButton(const std::string& id)
{
    if (heldButtons.insert(id).second) {
        emit commandReady(contracts::SetSwitch{.component_id = id, .closed = true});
    }
}

void SchematicCanvas::releaseButtons()
{
    for (const auto& id : std::exchange(heldButtons, {})) {
        emit commandReady(contracts::SetSwitch{.component_id = id, .closed = false});
    }
}

void SchematicCanvas::moveWiperTo(QPointF viewPosition)
{
    const auto component = std::ranges::find(shownCircuit.components, *draggedWiper, &contracts::Component::id);
    if (component == shownCircuit.components.end()) {
        return;
    }
    const auto start = toScene(component->pins.front().position);
    const auto travel = toScene(component->pins.back().position) - start;
    const auto distance = QPointF::dotProduct(sceneAt(viewPosition) - start, travel);
    setWiper(component->id, distance / QPointF::dotProduct(travel, travel));
}

bool SchematicCanvas::stepSelectedWipers(double step)
{
    const auto stepped = selected;
    bool hasWiper = false;
    for (const auto& id : stepped) {
        if (isOfType(id, "potentiometer")) {
            hasWiper = true;
            setWiper(id, shownWiper(id) + step);
        }
    }
    return hasWiper;
}

void SchematicCanvas::setWiper(const std::string& id, double position)
{
    const auto reachable = std::clamp(position, 0.0, 1.0);
    if (reachable != shownWiper(id)) {
        emit commandReady(contracts::SetWiper{.component_id = id, .position = reachable});
    }
}

double SchematicCanvas::shownWiper(const std::string& id) const
{
    const auto shown = shownSimulation.wiperPosition.find(id);
    return shown == shownSimulation.wiperPosition.end() ? centeredWiper : shown->second;
}

bool SchematicCanvas::isOfType(const std::string& id, std::string_view libraryId) const
{
    const auto component = std::ranges::find(shownCircuit.components, id, &contracts::Component::id);
    return component != shownCircuit.components.end() && component->library_id == libraryId;
}

void SchematicCanvas::keyReleaseEvent(QKeyEvent* event)
{
    if (event->key() != Qt::Key_Space) {
        QOpenGLWidget::keyReleaseEvent(event);
    } else if (!event->isAutoRepeat()) {
        releaseButtons();
    }
}

void SchematicCanvas::focusOutEvent(QFocusEvent* event)
{
    finishOperation();
    QOpenGLWidget::focusOutEvent(event);
}

}
