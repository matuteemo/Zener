#include <zener/ui/SchematicCanvas.hpp>

#include "CircuitPainter.hpp"
#include "Grid.hpp"
#include "HitTest.hpp"
#include "OverloadText.hpp"
#include "Probes.hpp"
#include "ReferenceText.hpp"
#include "References.hpp"

#include <zener/ui/ComponentLibraryPanel.hpp>

#include <QApplication>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEnterEvent>
#include <QEvent>
#include <QKeyEvent>
#include <QLineF>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QSurfaceFormat>
#include <QToolTip>
#include <QUuid>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <utility>

namespace zener::ui {

namespace {

constexpr int samplesPerPixel = 4;
constexpr double zoomPerWheelStep = 1.2;
constexpr double smallestZoom = 0.25;
constexpr double largestZoom = 4;
constexpr double wiperStep = 0.05;

std::string newUuid()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
}

std::optional<std::string> droppedLibraryId(const QMimeData* mime)
{
    if (mime == nullptr || !mime->hasFormat(componentMimeType)) {
        return std::nullopt;
    }
    const auto id = QString::fromUtf8(mime->data(componentMimeType)).toStdString();
    return id.empty() ? std::nullopt : std::optional{id};
}
}

SchematicCanvas::SchematicCanvas(QWidget* parent)
    : QOpenGLWidget(parent)
{
    auto surface = format();
    surface.setSamples(samplesPerPixel);
    setFormat(surface);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAcceptDrops(true);
}

void SchematicCanvas::setCircuit(contracts::Circuit circuit, contracts::CircuitNets nets)
{
    shownCircuit = std::move(circuit);
    shownNets = std::move(nets);
    std::erase_if(selected, [this](const std::string& id) {
        return std::ranges::find(shownCircuit.components, id, &contracts::Component::id)
                   == shownCircuit.components.end()
               && std::ranges::find(shownCircuit.wires, id, &contracts::Wire::id) == shownCircuit.wires.end()
               && !isProbeId(id, shownCircuit);
    });
    updateOverloadToolTip();
    update();
}

void SchematicCanvas::setCurrentMeasurableComponents(std::set<std::string> componentIds)
{
    currentMeasurableComponents = std::move(componentIds);
}

void SchematicCanvas::setSimulation(session::SimulationView simulation)
{
    if (simulation == shownSimulation) {
        return;
    }
    const auto wasSimulating = isSimulating();
    shownSimulation = std::move(simulation);
    if (isSimulating() != wasSimulating) {
        const auto activeProbePlacement = probePlacement;
        cancelGestures();
        probePlacement = activeProbePlacement;
    }
    update();
}

void SchematicCanvas::setOverloads(std::vector<session::Overload> overloads)
{
    if (overloads == shownOverloads) {
        return;
    }
    shownOverloads = std::move(overloads);
    updateOverloadToolTip();
    update();
}

QString SchematicCanvas::overloadText(const std::string& componentId) const
{
    if (std::ranges::find(shownCircuit.components, componentId, &contracts::Component::id)
        == shownCircuit.components.end()) {
        return {};
    }
    return formatComponentOverloads(componentId, shownOverloads);
}

void SchematicCanvas::startPlacement(std::string libraryId)
{
    if (isSimulating()) {
        return;
    }
    probePlacement.reset();
    wirePoints.clear();
    placement = Placement{.libraryId = std::move(libraryId)};
    setFocus();
    update();
}

void SchematicCanvas::startProbePlacement(ProbeKind kind)
{
    placement.reset();
    wirePoints.clear();
    probePlacement = kind;
    setFocus();
    update();
}

std::set<std::string> SchematicCanvas::selection() const
{
    return selected;
}

void SchematicCanvas::draw(QPainter& painter) const
{
    CircuitPainter circuitPainter(painter);
    circuitPainter.drawBackground(size(), toView({}), zoom);
    painter.save();
    painter.setTransform(viewTransform(), true);
    circuitPainter.drawSelection(shownCircuit, selected);
    circuitPainter.drawCircuit(circuitWithDraggedReference(), shownNets, shownSimulation);
    circuitPainter.drawOverloads(shownCircuit, shownOverloads);
    drawPreview(painter);
    painter.restore();
    if (const auto box = selectionBox()) {
        circuitPainter.drawSelectionBox(*box);
    }
}

void SchematicCanvas::drawPreview(QPainter& painter) const
{
    CircuitPainter circuitPainter(painter);
    if (dragPreview) {
        circuitPainter.drawComponentPreview(dragPreview->libraryId, gridPointAt(dragPreview->viewPosition), 0);
    }
    if (!mouse) {
        return;
    }
    const auto point = gridPointAt(*mouse);
    if (const auto offset = dragOffset(); offset != contracts::Point{}) {
        circuitPainter.drawMovementPreview(shownCircuit, selected, offset);
    }
    if (draggedWireEnd) {
        circuitPainter.drawWirePreview(pathToDraggedEnd());
    }
    if (draggedProbe && shownCircuit.probes) {
        const auto found = std::ranges::find(*shownCircuit.probes, *draggedProbe, &contracts::Probe::id);
        if (found != shownCircuit.probes->end()) {
            if (found->position) {
                circuitPainter.drawVoltageProbePreview(point);
            } else if (const auto target = measurablePinAt(sceneAt(*mouse), point, shownCircuit,
                                                           currentMeasurableComponents)) {
                const contracts::Probe previewProbe{.target = target};
                circuitPainter.drawCurrentProbePreview(toScene(point),
                                                       currentProbeDirection(previewProbe, shownCircuit)
                                                           .value_or(QPointF(1.0, 0.0)));
            } else {
                circuitPainter.drawCurrentProbePreview(sceneAt(*mouse),
                                                       currentProbeDirection(*found, shownCircuit)
                                                           .value_or(QPointF(1.0, 0.0)));
            }
        }
    }
    if (probePlacement) {
        if (*probePlacement == ProbeKind::Voltage) {
            circuitPainter.drawVoltageProbePreview(point);
        } else if (const auto target =
                       measurablePinAt(sceneAt(*mouse), point, shownCircuit, currentMeasurableComponents)) {
            const contracts::Probe previewProbe{.target = target};
            circuitPainter.drawCurrentProbePreview(toScene(point),
                                                   currentProbeDirection(previewProbe, shownCircuit)
                                                       .value_or(QPointF(1.0, 0.0)));
        } else {
            circuitPainter.drawCurrentProbePreview(sceneAt(*mouse), QPointF(1.0, 0.0));
        }
    } else if (placement) {
        circuitPainter.drawComponentPreview(placement->libraryId, point, placement->rotation);
    } else if (!wirePoints.empty()) {
        auto preview = wirePoints;
        extendTo(point, preview);
        circuitPainter.drawWirePreview(preview);
    }
}

QPointF SchematicCanvas::toView(contracts::Point point) const
{
    return viewTransform().map(toScene(point));
}

QTransform SchematicCanvas::viewTransform() const
{
    const auto origin = QPoint(width() / 2, height() / 2) + movement;
    return QTransform::fromTranslate(origin.x(), origin.y()).scale(zoom, zoom);
}

QPointF SchematicCanvas::sceneAt(QPointF viewPosition) const
{
    return viewTransform().inverted().map(viewPosition);
}

contracts::Point SchematicCanvas::gridPointAt(QPointF viewPosition) const
{
    return closestGridPoint(sceneAt(viewPosition));
}

bool SchematicCanvas::isIdle() const
{
    return !placement && !probePlacement && wirePoints.empty();
}

bool SchematicCanvas::isSimulating() const
{
    return shownSimulation.state == contracts::SimulationState::Running
           || shownSimulation.state == contracts::SimulationState::Paused;
}

void SchematicCanvas::cancelGestures()
{
    placement.reset();
    probePlacement.reset();
    dragPreview.reset();
    wirePoints.clear();
    pressed.reset();
    grabbed.reset();
    draggedReference.reset();
    draggedProbe.reset();
    draggedWireEnd.reset();
    dragging = false;
    finishOperation();
}

std::optional<QRectF> SchematicCanvas::selectionBox() const
{
    if (!pressed || !dragging || !isIdle() || isSimulating() || grabbed || draggedReference || draggedProbe
        || draggedWireEnd) {
        return std::nullopt;
    }
    return QRectF(*pressed, *mouse).normalized();
}

contracts::Point SchematicCanvas::dragOffset() const
{
    if (!grabbed || !isIdle()) {
        return {};
    }
    return closestGridPoint(sceneAt(*mouse) - *grabbed);
}

void SchematicCanvas::paintGL()
{
    QPainter painter(this);
    draw(painter);
}

void SchematicCanvas::mouseMoveEvent(QMouseEvent* event)
{
    if (draggedWiper) {
        moveWiperTo(event->position());
    }
    if (pressed && !dragging
        && QLineF(*pressed, event->position()).length() >= QApplication::startDragDistance()) {
        startDrag();
    }
    if (mouse && event->buttons().testFlag(Qt::MiddleButton)) {
        movement += event->position() - *mouse;
    }
    pointerInside = true;
    mouse = event->position();
    updateOverloadToolTip();
    update();
}

void SchematicCanvas::mousePressEvent(QMouseEvent* event)
{
    mouse = event->position();
    if (startOperation(*event)) {
        return;
    }
    if (event->button() == Qt::LeftButton) {
        pressed = mouse;
        grabbed.reset();
        dragging = false;
    }
}

void SchematicCanvas::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && finishMouseOperation()) {
        return;
    }
    if (event->button() != Qt::LeftButton || !pressed) {
        return;
    }
    mouse = event->position();
    const auto addToSelection = event->modifiers().testFlag(Qt::ControlModifier);
    if (const auto box = selectionBox()) {
        selectInside(*box, addToSelection);
    } else if (draggedProbe) {
        moveDraggedProbe();
    } else if (draggedReference) {
        moveReference();
    } else if (draggedWireEnd) {
        moveWireEnd();
    } else if (grabbed && isIdle()) {
        moveSelection();
    } else if (!dragging || !isIdle()) {
        clickAt(*pressed, addToSelection);
    }
    pressed.reset();
    grabbed.reset();
    draggedReference.reset();
    draggedProbe.reset();
    draggedWireEnd.reset();
    dragging = false;
    update();
}

void SchematicCanvas::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (startOperation(*event) || event->button() != Qt::LeftButton) {
        return;
    }
    if (isIdle()) {
        if (const auto probe = probeAt(sceneAt(event->position()), shownCircuit)) {
            emit editRequested(*probe);
            return;
        }
    }
    if (isSimulating()) {
        if (const auto id = componentAt(sceneAt(event->position()), shownCircuit);
            id && (isOfType(*id, "oscilloscope") || isOfType(*id, "multimeter"))) {
            emit editRequested(*id);
        }
        return;
    }
    if (isIdle()) {
        requestEditionAt(event->position());
    } else {
        finishWire();
    }
}

void SchematicCanvas::enterEvent(QEnterEvent* event)
{
    pointerInside = true;
    QOpenGLWidget::enterEvent(event);
}

void SchematicCanvas::leaveEvent(QEvent* event)
{
    pointerInside = false;
    QOpenGLWidget::leaveEvent(event);
}

void SchematicCanvas::updateOverloadToolTip()
{
    const auto hovered = mouse ? componentAt(sceneAt(*mouse), shownCircuit) : std::nullopt;
    const auto tip = hovered ? overloadText(*hovered) : QString{};
    if (toolTip() != tip) {
        setToolTip(tip);
    }
    if (!pointerInside || !mouse || !QToolTip::isVisible()) {
        return;
    }
    if (tip.isEmpty()) {
        QToolTip::hideText();
    } else if (QToolTip::text() != tip) {
        QToolTip::showText(mapToGlobal(mouse->toPoint()), tip, this);
    }
}

void SchematicCanvas::wheelEvent(QWheelEvent* event)
{
    const auto anchor = sceneAt(event->position());
    const auto steps = event->angleDelta().y() / static_cast<double>(QWheelEvent::DefaultDeltasPerStep);
    zoom = std::clamp(zoom * std::pow(zoomPerWheelStep, steps), smallestZoom, largestZoom);
    movement += event->position() - viewTransform().map(anchor);
    event->accept();
    update();
}

void SchematicCanvas::keyPressEvent(QKeyEvent* event)
{
    switch (event->key()) {
    case Qt::Key_R:
        if (placement) {
            placement->rotation = (placement->rotation + 90) % 360;
        }
        break;
    case Qt::Key_Escape: {
        const bool hadActiveGesture = !isIdle() || dragging || draggedProbe || draggedReference || draggedWireEnd
                                      || draggedWiper;
        cancelGestures();
        if (!hadActiveGesture) {
            selected.clear();
        }
        break;
    }
    case Qt::Key_Delete:
        deleteSelection();
        break;
    case Qt::Key_Space:
        operateSelectedSwitches();
        break;
    case Qt::Key_Up:
    case Qt::Key_Right:
        if (!stepSelectedWipers(wiperStep)) {
            QOpenGLWidget::keyPressEvent(event);
        }
        break;
    case Qt::Key_Down:
    case Qt::Key_Left:
        if (!stepSelectedWipers(-wiperStep)) {
            QOpenGLWidget::keyPressEvent(event);
        }
        break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        finishWire();
        break;
    default:
        QOpenGLWidget::keyPressEvent(event);
        return;
    }
    update();
}

void SchematicCanvas::startDrag()
{
    dragging = true;
    if (!isIdle()) {
        return;
    }
    if (const auto probe = probeAt(sceneAt(*pressed), shownCircuit)) {
        if (isSimulating() || !selected.contains(*probe) || selected.size() == 1U) {
            selected = {*probe};
            draggedProbe = *probe;
            return;
        }
        grabbed = sceneAt(*pressed);
        return;
    }
    if (isSimulating()) {
        return;
    }
    draggedWireEnd = selectedWireEndAt(gridPointAt(*pressed));
    if (draggedWireEnd) {
        return;
    }
    draggedReference = referenceAt(sceneAt(*pressed), shownCircuit, QFontMetricsF(font()));
    if (draggedReference) {
        return;
    }
    auto element = componentAt(sceneAt(*pressed), shownCircuit);
    if (!element) {
        element = wireToGrabAt(*pressed);
    }
    if (!element) {
        return;
    }
    grabbed = sceneAt(*pressed);
    if (!selected.contains(*element)) {
        selected = {*element};
    }
}

void SchematicCanvas::moveSelection()
{
    const auto offset = dragOffset();
    if (offset != contracts::Point{} && !selected.empty()) {
        emit commandReady(contracts::MoveElements{.element_ids = {selected.begin(), selected.end()},
                                                  .offset = offset});
    }
}

contracts::Circuit SchematicCanvas::circuitWithDraggedReference() const
{
    auto circuit = shownCircuit;
    if (!draggedReference) {
        return circuit;
    }
    const auto component = std::ranges::find(circuit.components, *draggedReference, &contracts::Component::id);
    if (component != circuit.components.end()) {
        const auto start = referenceArea(*component, QFontMetricsF(font())).center() - toScene(component->position);
        component->reference_offset = toCircuit(start + sceneAt(*mouse) - sceneAt(*pressed));
    }
    return circuit;
}

void SchematicCanvas::moveReference()
{
    const auto circuit = circuitWithDraggedReference();
    const auto component = std::ranges::find(circuit.components, *draggedReference, &contracts::Component::id);
    if (component != circuit.components.end()) {
        emit commandReady(contracts::SetParameters{.component_id = component->id,
                                                   .reference_offset = component->reference_offset});
    }
}

void SchematicCanvas::deleteSelection()
{
    if (selected.empty()) {
        return;
    }
    if (!isSimulating()) {
        emit commandReady(contracts::DeleteElements{.element_ids = {selected.begin(), selected.end()}});
        return;
    }
    std::vector<std::string> probeIds;
    if (shownCircuit.probes) {
        for (const auto& probe : *shownCircuit.probes) {
            if (selected.contains(probe.id)) {
                probeIds.push_back(probe.id);
            }
        }
    }
    if (!probeIds.empty()) {
        emit commandReady(contracts::DeleteElements{.element_ids = std::move(probeIds)});
    }
}

void SchematicCanvas::requestEditionAt(QPointF viewPosition)
{
    if (const auto named = referenceAt(sceneAt(viewPosition), shownCircuit, QFontMetricsF(font()))) {
        emit editRequested(*named);
        return;
    }
    const auto id = componentAt(sceneAt(viewPosition), shownCircuit);
    if (!id) {
        return;
    }
    const auto component = std::ranges::find(shownCircuit.components, *id, &contracts::Component::id);
    if (!component->parameters.empty()) {
        emit editRequested(*id);
    }
}

void SchematicCanvas::clickAt(QPointF viewPosition, bool addToSelection)
{
    const auto point = gridPointAt(viewPosition);
    if (probePlacement) {
        placeProbeAt(viewPosition);
    } else if (placement) {
        placeAt(point);
    } else if (!wirePoints.empty()) {
        addWirePoint(point);
    } else if (addToSelection) {
        toggleAt(viewPosition);
    } else if (isSimulating()) {
        operateAt(viewPosition);
    } else {
        selectAt(viewPosition);
        if (selected.empty()) {
            addWirePoint(point);
        }
    }
}

void SchematicCanvas::selectAt(QPointF viewPosition)
{
    selected.clear();
    if (const auto element = selectableAt(viewPosition)) {
        selected.insert(*element);
    }
}

std::optional<std::string> SchematicCanvas::selectableAt(QPointF viewPosition) const
{
    const auto place = sceneAt(viewPosition);
    if (auto probe = probeAt(place, shownCircuit)) {
        return probe;
    }
    if (!isPin(gridPointAt(viewPosition), shownCircuit)) {
        if (auto named = referenceAt(place, shownCircuit, QFontMetricsF(font()))) {
            return named;
        }
    }
    if (auto component = componentAt(place, shownCircuit)) {
        return component;
    }
    return wireToGrabAt(viewPosition);
}

void SchematicCanvas::toggleAt(QPointF viewPosition)
{
    auto element = selectableAt(viewPosition);
    if (!element) {
        element = wireAt(gridPointAt(viewPosition), shownCircuit);
    }
    if (element && selected.erase(*element) == 0) {
        selected.insert(*element);
    }
}

void SchematicCanvas::selectInside(const QRectF& box, bool addToSelection)
{
    if (!addToSelection) {
        selected.clear();
    }
    selected.merge(elementsInside(QRectF(sceneAt(box.topLeft()), sceneAt(box.bottomRight())), shownCircuit));
}

void SchematicCanvas::placeAt(contracts::Point point)
{
    emit commandReady(contracts::PlaceComponent{.id = newUuid(),
                                                .reference = firstFreeReference(placement->libraryId, shownCircuit),
                                                .library_id = placement->libraryId,
                                                .position = point,
                                                .rotation = placement->rotation});
}

void SchematicCanvas::placeProbeAt(QPointF viewPosition)
{
    const auto point = gridPointAt(viewPosition);
    if (*probePlacement == ProbeKind::Voltage) {
        emit commandReady(contracts::PlaceProbe{.id = newUuid(),
                                                .reference = firstFreeProbeReference(shownCircuit),
                                                .position = point});
        return;
    }
    const auto target = measurablePinAt(sceneAt(viewPosition), point, shownCircuit, currentMeasurableComponents);
    if (!target) {
        emit placementRejected("A current probe needs a pin of a component with two pins");
        return;
    }
    emit commandReady(contracts::PlaceProbe{.id = newUuid(),
                                            .reference = firstFreeProbeReference(shownCircuit),
                                            .target = *target});
}

void SchematicCanvas::moveDraggedProbe()
{
    if (!shownCircuit.probes) {
        return;
    }
    const auto probe = std::ranges::find(*shownCircuit.probes, *draggedProbe, &contracts::Probe::id);
    if (probe == shownCircuit.probes->end()) {
        return;
    }
    const auto point = gridPointAt(*mouse);
    if (probe->position) {
        if (point != *probe->position) {
            emit commandReady(contracts::MoveProbe{.probe_id = probe->id, .position = point});
        }
        return;
    }
    if (const auto target = measurablePinAt(sceneAt(*mouse), point, shownCircuit, currentMeasurableComponents);
        target && (!probe->target || *target != *probe->target)) {
        emit commandReady(contracts::MoveProbe{.probe_id = probe->id, .target = *target});
    }
}

void SchematicCanvas::addWirePoint(contracts::Point point)
{
    if (wirePoints.empty()) {
        wirePoints.push_back(point);
        return;
    }
    extendTo(point, wirePoints);
    if (wirePoints.size() > 1 && (isPin(point, shownCircuit) || wireAt(point, shownCircuit))) {
        finishWire();
    }
}

void SchematicCanvas::finishWire()
{
    const auto points = std::exchange(wirePoints, {});
    if (points.size() > 1) {
        emit commandReady(contracts::AddWire{.id = newUuid(), .points = points});
    }
    update();
}

void SchematicCanvas::dragEnterEvent(QDragEnterEvent* event)
{
    if (!isSimulating() && droppedLibraryId(event->mimeData())) {
        event->acceptProposedAction();
        return;
    }
    event->ignore();
}

void SchematicCanvas::dragMoveEvent(QDragMoveEvent* event)
{
    const auto id = isSimulating() ? std::nullopt : droppedLibraryId(event->mimeData());
    if (!id) {
        dragPreview.reset();
        event->ignore();
        update();
        return;
    }
    dragPreview = DragPreview{.libraryId = *id, .viewPosition = event->position()};
    event->acceptProposedAction();
    update();
}

void SchematicCanvas::dragLeaveEvent(QDragLeaveEvent* event)
{
    dragPreview.reset();
    event->accept();
    update();
}

void SchematicCanvas::dropEvent(QDropEvent* event)
{
    const auto id = isSimulating() ? std::nullopt : droppedLibraryId(event->mimeData());
    dragPreview.reset();
    if (!id) {
        event->ignore();
        update();
        return;
    }
    emit commandReady(contracts::PlaceComponent{.id = newUuid(),
                                                .reference = firstFreeReference(*id, shownCircuit),
                                                .library_id = *id,
                                                .position = gridPointAt(event->position()),
                                                .rotation = 0});
    setFocus();
    event->acceptProposedAction();
    update();
}

}
