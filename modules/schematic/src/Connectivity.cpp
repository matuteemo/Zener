#include <zener/schematic/Connectivity.hpp>

#include "Geometry.hpp"

#include <algorithm>
#include <numeric>
#include <optional>
#include <vector>

namespace zener::schematic {

namespace {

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

std::optional<std::size_t> netAt(const contracts::Point& position, const contracts::Circuit& circuit,
                                 const contracts::CircuitNets& nets)
{
    for (std::size_t index = 0; index < circuit.components.size(); ++index) {
        const auto& pins = circuit.components[index].pins;
        const auto pin = std::ranges::find(pins, position, &contracts::Pin::position);
        if (pin != pins.end()) {
            return nets.componentPins[index][static_cast<std::size_t>(pin - pins.begin())];
        }
    }
    const auto wire = std::ranges::find_if(
        circuit.wires, [&](const auto& candidate) { return liesOn(position, candidate.points); });
    return wire == circuit.wires.end()
               ? std::nullopt
               : std::optional{nets.wires[static_cast<std::size_t>(wire - circuit.wires.begin())]};
}

std::vector<std::optional<std::size_t>> netsOfProbes(const contracts::Circuit& circuit,
                                                     const contracts::CircuitNets& nets)
{
    std::vector<std::optional<std::size_t>> found;
    if (circuit.probes) {
        for (const auto& probe : *circuit.probes) {
            found.push_back(probe.position ? netAt(*probe.position, circuit, nets) : std::nullopt);
        }
    }
    return found;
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
    nets.probes = netsOfProbes(circuit, nets);
    return nets;
}

}
