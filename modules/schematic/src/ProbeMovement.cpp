#include "ProbeMovement.hpp"

#include "Checks.hpp"
#include "Geometry.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <vector>

namespace zener::schematic {

namespace {

using contracts::Circuit;
using contracts::Point;
using contracts::Wire;

std::optional<Point> followPin(const Point& position, const Circuit& original, const Circuit& moved)
{
    std::optional<Point> still;
    for (std::size_t index = 0; index < original.components.size(); ++index) {
        const auto& pins = original.components[index].pins;
        for (std::size_t pin = 0; pin < pins.size(); ++pin) {
            if (pins[pin].position != position) {
                continue;
            }
            const auto& next = moved.components[index].pins[pin].position;
            if (next != position) {
                return next;
            }
            still = position;
        }
    }
    return still;
}

double distanceBetween(const Point& left, const Point& right)
{
    return std::hypot(static_cast<double>(left.x) - static_cast<double>(right.x),
                      static_cast<double>(left.y) - static_cast<double>(right.y));
}

Point closestPoint(const Point& position, Path route)
{
    Point closest = route.front();
    double shortest = std::numeric_limits<double>::infinity();
    for (std::size_t index = 1; index < route.size(); ++index) {
        const auto [left, right] = std::minmax(route[index - 1].x, route[index].x);
        const auto [top, bottom] = std::minmax(route[index - 1].y, route[index].y);
        const Point candidate{.x = std::clamp(position.x, left, right), .y = std::clamp(position.y, top, bottom)};
        if (const auto distance = distanceBetween(position, candidate); distance < shortest) {
            shortest = distance;
            closest = candidate;
        }
    }
    return closest;
}

bool movedWhole(const Wire& original, const Wire& moved, const Point& offset)
{
    return std::ranges::equal(original.points, moved.points, [&](const Point& before, const Point& after) {
        return subtract(after.x, offset.x) == before.x && subtract(after.y, offset.y) == before.y;
    });
}

Point followWire(const Point& position, const Circuit& original, const Circuit& moved, const Point& offset)
{
    const auto wire =
        std::ranges::find_if(original.wires, [&](const Wire& candidate) { return liesOn(position, candidate.points); });
    if (wire == original.wires.end()) {
        return position;
    }
    const auto* next = findElement(moved.wires, wire->id);
    if (next == nullptr) {
        const auto& points = wire->points;
        return translate(points.front(), offset) == points.back() ? points.back() : points.front();
    }
    return movedWhole(*wire, *next, offset) ? translate(position, offset) : closestPoint(position, next->points);
}

}

void moveProbes(Circuit& moved, const Circuit& original, const std::set<std::string>& elementIds,
                const Point& offset)
{
    if (!moved.probes) {
        return;
    }
    for (auto& probe : *moved.probes) {
        if (!probe.position) {
            continue;
        }
        if (elementIds.contains(probe.id)) {
            probe.position = translate(*probe.position, offset);
        } else if (const auto pin = followPin(*probe.position, original, moved)) {
            probe.position = pin;
        } else {
            probe.position = followWire(*probe.position, original, moved, offset);
        }
    }
}

}
