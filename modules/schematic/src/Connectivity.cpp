#include <zener/schematic/Connectivity.hpp>

#include <algorithm>
#include <numeric>
#include <span>

namespace zener::schematic {

namespace {

using contracts::Point;
using Path = std::span<const Point>;

bool liesBetween(const Point& point, const Point& start, const Point& end)
{
    const auto [left, right] = std::minmax(start.x, end.x);
    const auto [top, bottom] = std::minmax(start.y, end.y);
    return left <= point.x && point.x <= right && top <= point.y && point.y <= bottom;
}

bool liesOn(const Point& point, Path path)
{
    if (path.size() == 1) {
        return point == path.front();
    }
    for (std::size_t index = 1; index < path.size(); ++index) {
        if (liesBetween(point, path[index - 1], path[index])) {
            return true;
        }
    }
    return false;
}

bool areConnected(Path left, Path right)
{
    return std::ranges::any_of(left, [&](const auto& point) { return liesOn(point, right); }) ||
           std::ranges::any_of(right, [&](const auto& point) { return liesOn(point, left); });
}

std::vector<Path> pathsOf(const contracts::Circuit& circuit)
{
    std::vector<Path> paths;
    for (const auto& component : circuit.components) {
        for (const auto& pin : component.pins) {
            paths.emplace_back(&pin.position, 1);
        }
    }
    for (const auto& wire : circuit.wires) {
        paths.emplace_back(wire.points);
    }
    return paths;
}

std::size_t rootOf(std::vector<std::size_t>& parents, std::size_t element)
{
    while (parents[element] != element) {
        parents[element] = parents[parents[element]];
        element = parents[element];
    }
    return element;
}

std::vector<std::size_t> netOfEachPath(const std::vector<Path>& paths)
{
    std::vector<std::size_t> parents(paths.size());
    std::iota(parents.begin(), parents.end(), std::size_t{0});
    for (std::size_t first = 0; first < paths.size(); ++first) {
        for (std::size_t second = first + 1; second < paths.size(); ++second) {
            if (areConnected(paths[first], paths[second])) {
                parents[rootOf(parents, second)] = rootOf(parents, first);
            }
        }
    }
    std::vector<std::size_t> nets(paths.size());
    for (std::size_t element = 0; element < paths.size(); ++element) {
        nets[element] = rootOf(parents, element);
    }
    return nets;
}

}

contracts::CircuitNets findNets(const contracts::Circuit& circuit)
{
    const auto netOfPaths = netOfEachPath(pathsOf(circuit));
    auto next = netOfPaths.begin();
    contracts::CircuitNets nets;
    for (const auto& component : circuit.components) {
        const auto end = next + static_cast<std::ptrdiff_t>(component.pins.size());
        nets.componentPins.emplace_back(next, end);
        next = end;
    }
    nets.wires.assign(next, netOfPaths.end());
    return nets;
}

}
