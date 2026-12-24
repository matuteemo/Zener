#include <zener/ui/SchematicCanvas.hpp>

#include "Grid.hpp"
#include "HitTest.hpp"

#include <algorithm>

namespace zener::ui {

std::optional<std::string> SchematicCanvas::wireToGrabAt(QPointF viewPosition) const
{
    const auto point = gridPointAt(viewPosition);
    return isPin(point, shownCircuit) ? std::nullopt : wireAt(point, shownCircuit);
}

std::optional<SchematicCanvas::WireEnd> SchematicCanvas::selectedWireEndAt(contracts::Point point) const
{
    if (selected.size() != 1) {
        return std::nullopt;
    }
    const auto wire = std::ranges::find(shownCircuit.wires, *selected.begin(), &contracts::Wire::id);
    if (wire == shownCircuit.wires.end() || (point != wire->points.front() && point != wire->points.back())) {
        return std::nullopt;
    }
    return WireEnd{.wireId = wire->id, .isFirst = point == wire->points.front()};
}

std::vector<contracts::Point> SchematicCanvas::pathToDraggedEnd() const
{
    const auto wire = std::ranges::find(shownCircuit.wires, draggedWireEnd->wireId, &contracts::Wire::id);
    if (wire == shownCircuit.wires.end()) {
        return {};
    }
    auto path = wire->points;
    if (draggedWireEnd->isFirst) {
        std::ranges::reverse(path);
    }
    path.pop_back();
    extendTo(gridPointAt(*mouse), path);
    return path;
}

void SchematicCanvas::moveWireEnd()
{
    const auto wire = std::ranges::find(shownCircuit.wires, draggedWireEnd->wireId, &contracts::Wire::id);
    if (wire == shownCircuit.wires.end()) {
        return;
    }
    const auto target = gridPointAt(*mouse);
    if (target != wire->points.front() && target != wire->points.back()) {
        emit commandReady(contracts::MoveWireEnd{
            .wire_id = wire->id, .end = draggedWireEnd->isFirst ? "first" : "last", .position = target});
    }
}

}
