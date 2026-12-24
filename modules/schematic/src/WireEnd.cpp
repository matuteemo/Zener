#include "WireEnd.hpp"

#include "Geometry.hpp"

#include <zener/schematic/InvalidCircuit.hpp>

#include <algorithm>
#include <array>
#include <span>
#include <utility>

namespace zener::schematic {

namespace {

using contracts::Circuit;
using contracts::Point;

using Points = std::vector<Point>;

bool isHorizontal(const Point& start, const Point& end)
{
    return start.y == end.y;
}

bool isFreeToSlide(std::span<const Point, 3> path, std::size_t wire, const Circuit& circuit)
{
    const auto touches = [&](const Point& point) {
        return point != path.front() && point != path.back() && liesOn(point, path);
    };
    const bool touchesAPin = std::ranges::any_of(circuit.components, [&](const auto& component) {
        return std::ranges::any_of(component.pins, touches, &contracts::Pin::position);
    });
    if (touchesAPin) {
        return false;
    }
    for (std::size_t index = 0; index < circuit.wires.size(); ++index) {
        const auto& points = circuit.wires[index].points;
        if (index != wire && (std::ranges::any_of(points, touches) || liesOn(path[1], points))) {
            return false;
        }
    }
    return true;
}

Points startAt(const Point& target, std::span<const Point> rest)
{
    while (rest.size() > 1 && liesOn(target, rest.first(2))) {
        rest = rest.subspan(1);
    }
    Points points{target};
    points.insert(points.end(), rest.begin(), rest.end());
    return points;
}

Points moveFirstPoint(const Point& target, const Points& points, std::size_t wire, const Circuit& circuit)
{
    const auto old = points[0];
    const auto next = points[1];
    const std::span rest = std::span(points).subspan(1);
    const bool horizontal = isHorizontal(old, next);
    if (horizontal ? target.y == old.y : target.x == old.x) {
        return startAt(target, rest);
    }
    const auto levelWithNext = horizontal ? Point{.x = next.x, .y = target.y} : Point{.x = target.x, .y = next.y};
    const auto onTheLine = horizontal ? Point{.x = target.x, .y = old.y} : Point{.x = old.x, .y = target.y};

    Points moved{target};
    if (points.size() > 2 && isHorizontal(next, points[2]) != horizontal &&
        isFreeToSlide(std::span(points).first<3>(), wire, circuit)) {
        moved.push_back(levelWithNext);
        moved.insert(moved.end(), rest.begin() + 1, rest.end());
        return moved;
    }
    moved.push_back(liesOn(old, std::array{target, onTheLine, next}) ? levelWithNext : onTheLine);
    moved.insert(moved.end(), rest.begin(), rest.end());
    return moved;
}

Points route(const Point& target, const Points& points, std::size_t wire, const Circuit& circuit)
{
    if (target == points.back()) {
        throw InvalidCircuit("the ends of a wire must be in different places");
    }
    if (target == points.front()) {
        return points;
    }
    auto moved = moveFirstPoint(target, points, wire, circuit);
    const auto repeated = std::ranges::unique(moved);
    moved.erase(repeated.begin(), repeated.end());
    return moved;
}

}

std::vector<Point> routeWithFirstPointAt(const Point& target, std::size_t wire, const Circuit& circuit)
{
    return route(target, circuit.wires[wire].points, wire, circuit);
}

std::vector<Point> routeWithLastPointAt(const Point& target, std::size_t wire, const Circuit& circuit)
{
    auto points = circuit.wires[wire].points;
    std::ranges::reverse(points);
    points = route(target, points, wire, circuit);
    std::ranges::reverse(points);
    return points;
}

}
