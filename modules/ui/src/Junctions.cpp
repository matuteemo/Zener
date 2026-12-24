#include "Junctions.hpp"

#include <algorithm>
#include <array>

namespace zener::ui {

namespace {

using contracts::Circuit;
using contracts::Point;

constexpr std::ptrdiff_t branchesOfAJunction = 3;

std::ptrdiff_t directionsOfWiresAt(Point point, const Circuit& circuit)
{
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
    for (const auto& wire : circuit.wires) {
        for (std::size_t end = 1; end < wire.points.size(); ++end) {
            const auto [minX, maxX] = std::minmax({wire.points[end - 1].x, wire.points[end].x});
            const auto [minY, maxY] = std::minmax({wire.points[end - 1].y, wire.points[end].y});
            if (point.x < minX || point.x > maxX || point.y < minY || point.y > maxY) {
                continue;
            }
            left = left || point.x > minX;
            right = right || point.x < maxX;
            up = up || point.y > minY;
            down = down || point.y < maxY;
        }
    }
    const std::array directions{left, right, up, down};
    return std::ranges::count(directions, true);
}

std::ptrdiff_t pinsAt(Point point, const Circuit& circuit)
{
    std::ptrdiff_t count = 0;
    for (const auto& component : circuit.components) {
        count += std::ranges::count(component.pins, point, &contracts::Pin::position);
    }
    return count;
}

}

std::vector<Junction> findJunctions(const Circuit& circuit, const contracts::CircuitNets& nets)
{
    std::vector<Junction> candidates;
    for (std::size_t index = 0; index < circuit.components.size(); ++index) {
        const auto& pins = circuit.components[index].pins;
        for (std::size_t pin = 0; pin < pins.size(); ++pin) {
            candidates.push_back({pins[pin].position, nets.componentPins.at(index).at(pin)});
        }
    }
    for (std::size_t index = 0; index < circuit.wires.size(); ++index) {
        for (const auto point : circuit.wires[index].points) {
            candidates.push_back({point, nets.wires.at(index)});
        }
    }
    std::erase_if(candidates, [&circuit](const Junction& candidate) {
        const auto directions = directionsOfWiresAt(candidate.position, circuit);
        const auto pins = pinsAt(candidate.position, circuit);
        const bool isConnectedTerminal = directions > 0 && pins > 0;
        return !isConnectedTerminal && directions + pins < branchesOfAJunction;
    });
    return candidates;
}

}
