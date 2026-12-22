#include "Movement.hpp"

#include "Geometry.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>
#include <vector>

namespace zener::schematic {

namespace {

using contracts::Circuit;
using contracts::Point;
using contracts::Wire;

struct MovingEnds {
    bool front{};
    bool back{};

    bool both() const { return front && back; }
};

class Movement {
public:
    Movement(const Circuit& original, const std::set<std::string>& elementIds)
        : circuit{original}, endsOfWires(original.wires.size())
    {
        for (const auto& component : circuit.components) {
            movedComponents.push_back(elementIds.contains(component.id));
        }
        for (std::size_t index = 0; index < circuit.wires.size(); ++index) {
            const bool isNamed = elementIds.contains(circuit.wires[index].id);
            endsOfWires[index] = {.front = isNamed, .back = isNamed};
        }
        while (findFollowingEnds()) {
        }
    }

    bool movesComponent(std::size_t index) const { return movedComponents[index]; }
    MovingEnds endsOf(std::size_t wire) const { return endsOfWires[wire]; }

    bool isFreeToReshape(std::size_t movedWire, const std::array<Point, 3>& path) const
    {
        const auto touches = [&](const Point& point) { return point != path.back() && liesOn(point, path); };
        for (std::size_t index = 0; index < circuit.components.size(); ++index) {
            if (!movedComponents[index] && std::ranges::any_of(circuit.components[index].pins, touches,
                                                               &contracts::Pin::position)) {
                return false;
            }
        }
        for (std::size_t index = 0; index < circuit.wires.size(); ++index) {
            if (index != movedWire && !endsOfWires[index].both() && wireTouches(index, path)) {
                return false;
            }
        }
        return true;
    }

private:
    bool findFollowingEnds()
    {
        bool found = false;
        for (std::size_t index = 0; index < circuit.wires.size(); ++index) {
            const auto& points = circuit.wires[index].points;
            auto& ends = endsOfWires[index];
            const auto before = ends;
            ends.front = ends.front || liesOnMovedElement(points.front());
            ends.back = ends.back || liesOnMovedElement(points.back());
            found = found || before.front != ends.front || before.back != ends.back;
        }
        return found;
    }

    bool liesOnMovedElement(const Point& point) const
    {
        for (std::size_t index = 0; index < circuit.components.size(); ++index) {
            const auto& pins = circuit.components[index].pins;
            if (movedComponents[index] && std::ranges::find(pins, point, &contracts::Pin::position) != pins.end()) {
                return true;
            }
        }
        for (std::size_t index = 0; index < circuit.wires.size(); ++index) {
            if (endsOfWires[index].both() && liesOn(point, circuit.wires[index].points)) {
                return true;
            }
        }
        return false;
    }

    bool wireTouches(std::size_t index, const std::array<Point, 3>& path) const
    {
        const auto& points = circuit.wires[index].points;
        const auto ends = endsOfWires[index];
        const auto moves = [&](const Point& point) {
            return (ends.front && point == points.front()) || (ends.back && point == points.back());
        };
        const auto [start, corner, end] = path;
        return std::ranges::any_of(points,
                                   [&](const Point& point) {
                                       return !moves(point) && point != end && liesOn(point, path);
                                   }) ||
               liesOn(corner, points) || (!moves(start) && liesOn(start, points));
    }

    const Circuit& circuit;
    std::vector<bool> movedComponents;
    std::vector<MovingEnds> endsOfWires;
};

bool isHorizontal(const Point& start, const Point& end)
{
    return start.y == end.y;
}

std::vector<Point> joinStraightSegments(std::vector<Point> points, std::size_t wire, const Movement& movement)
{
    while (points.size() > 2 && points[0] != points[2] &&
           isHorizontal(points[0], points[1]) == isHorizontal(points[1], points[2]) &&
           movement.isFreeToReshape(wire, {points[0], points[1], points[2]})) {
        points.erase(points.begin() + 1);
    }
    return points;
}

std::vector<Point> moveFirstPoint(std::vector<Point> points, const Point& offset, std::size_t wire,
                                  const Movement& movement)
{
    points = joinStraightSegments(std::move(points), wire, movement);
    const auto start = points[0];
    const auto next = points[1];
    const auto target = translate(start, offset);
    const bool horizontal = isHorizontal(start, next);
    points.front() = target;
    if (horizontal ? target.y == start.y : target.x == start.x) {
        return points;
    }
    if (points.size() > 2 && isHorizontal(next, points[2]) != horizontal &&
        movement.isFreeToReshape(wire, {start, next, points[2]})) {
        points[1] = horizontal ? Point{.x = next.x, .y = target.y} : Point{.x = target.x, .y = next.y};
        return points;
    }
    points.insert(points.begin() + 1,
                  horizontal ? Point{.x = target.x, .y = start.y} : Point{.x = start.x, .y = target.y});
    return points;
}

std::vector<Point> moveWire(std::vector<Point> points, const Point& offset, std::size_t wire,
                            const Movement& movement)
{
    const auto ends = movement.endsOf(wire);
    if (ends.both()) {
        for (auto& point : points) {
            point = translate(point, offset);
        }
        return points;
    }
    if (ends.front) {
        points = moveFirstPoint(std::move(points), offset, wire, movement);
    } else if (ends.back) {
        std::ranges::reverse(points);
        points = moveFirstPoint(std::move(points), offset, wire, movement);
        std::ranges::reverse(points);
    }
    const auto repeated = std::ranges::unique(points);
    points.erase(repeated.begin(), repeated.end());
    return points;
}

}

Circuit moveElements(Circuit circuit, const std::set<std::string>& elementIds, const Point& offset)
{
    const auto original = circuit;
    const Movement movement{original, elementIds};
    for (std::size_t index = 0; index < circuit.components.size(); ++index) {
        if (movement.movesComponent(index)) {
            auto& component = circuit.components[index];
            component.position = translate(component.position, offset);
            for (auto& pin : component.pins) {
                pin.position = translate(pin.position, offset);
            }
        }
    }
    for (std::size_t index = 0; index < circuit.wires.size(); ++index) {
        auto& points = circuit.wires[index].points;
        points = moveWire(std::move(points), offset, index, movement);
    }
    std::erase_if(circuit.wires, [](const Wire& wire) { return wire.points.size() < 2; });
    return circuit;
}

}
