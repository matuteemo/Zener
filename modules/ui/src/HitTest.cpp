#include "HitTest.hpp"

#include "Grid.hpp"
#include "Probes.hpp"
#include "Symbols.hpp"

#include <QPolygonF>

#include <algorithm>
#include <ranges>

namespace zener::ui {

namespace {

using contracts::Circuit;
using contracts::Component;
using contracts::Point;
using contracts::Wire;

QRectF bodyOf(const Component& component)
{
    return turnedBody(symbolOf(component.library_id), component.rotation).translated(toScene(component.position));
}

bool passesThrough(const Wire& wire, Point point)
{
    for (std::size_t end = 1; end < wire.points.size(); ++end) {
        const auto [minX, maxX] = std::minmax({wire.points[end - 1].x, wire.points[end].x});
        const auto [minY, maxY] = std::minmax({wire.points[end - 1].y, wire.points[end].y});
        if (point.x >= minX && point.x <= maxX && point.y >= minY && point.y <= maxY) {
            return true;
        }
    }
    return false;
}

}

QRectF areaOf(const Component& component)
{
    QPolygonF outline(bodyOf(component));
    for (const auto& pin : component.pins) {
        outline.append(toScene(pin.position));
    }
    return outline.boundingRect();
}

std::optional<std::string> componentAt(QPointF scenePoint, const Circuit& circuit)
{
    for (const auto& component : std::views::reverse(circuit.components)) {
        if (bodyOf(component).contains(scenePoint)) {
            return component.id;
        }
    }
    return std::nullopt;
}

std::optional<std::string> wireAt(Point point, const Circuit& circuit)
{
    for (const auto& wire : std::views::reverse(circuit.wires)) {
        if (passesThrough(wire, point)) {
            return wire.id;
        }
    }
    return std::nullopt;
}

bool isPin(Point point, const Circuit& circuit)
{
    return std::ranges::any_of(circuit.components, [point](const Component& component) {
        return std::ranges::find(component.pins, point, &contracts::Pin::position) != component.pins.end();
    });
}

std::set<std::string> elementsInside(const QRectF& box, const Circuit& circuit)
{
    std::set<std::string> found;
    for (const auto& component : circuit.components) {
        if (box.contains(areaOf(component))) {
            found.insert(component.id);
        }
    }
    for (const auto& wire : circuit.wires) {
        if (std::ranges::all_of(wire.points, [&box](Point point) { return box.contains(toScene(point)); })) {
            found.insert(wire.id);
        }
    }
    if (circuit.probes) {
        for (const auto& probe : *circuit.probes) {
            if (const auto anchor = probeAnchor(probe, circuit); anchor && box.contains(toScene(*anchor))) {
                found.insert(probe.id);
            }
        }
    }
    return found;
}

}
