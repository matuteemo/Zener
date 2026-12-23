#include <zener/schematic/NetlistCompiler.hpp>

#include <zener/contracts/Placeholders.hpp>
#include <zener/schematic/Connectivity.hpp>
#include <zener/schematic/InvalidCircuit.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string_view>

namespace zener::schematic {

namespace {

using contracts::Component;

struct ConnectedComponent {
    const Component& component;
    std::vector<std::size_t> nets;
};

using NodeNames = std::map<std::size_t, std::string>;

bool isGround(const Component& component)
{
    return component.library_id == "ground";
}

void requireSomethingToSimulate(const contracts::Circuit& circuit)
{
    if (std::ranges::none_of(circuit.components, isGround)) {
        throw InvalidCircuit("the circuit has no ground");
    }
    if (std::ranges::all_of(circuit.components, isGround)) {
        throw InvalidCircuit("the circuit has only grounds, so there is nothing to simulate");
    }
}

std::vector<ConnectedComponent> connectInReferenceOrder(const contracts::Circuit& circuit)
{
    const auto nets = findNets(circuit);
    std::map<std::string_view, std::size_t> indexes;
    for (std::size_t index = 0; index < circuit.components.size(); ++index) {
        indexes.emplace(circuit.components[index].reference, index);
    }
    std::vector<ConnectedComponent> connected;
    for (const auto& [reference, index] : indexes) {
        connected.push_back({circuit.components[index], nets.componentPins[index]});
    }
    return connected;
}

void requireConnectedPins(const std::vector<ConnectedComponent>& components)
{
    std::map<std::size_t, std::size_t> pinsOfNet;
    for (const auto& [component, nets] : components) {
        for (const auto net : nets) {
            ++pinsOfNet[net];
        }
    }
    for (const auto& [component, nets] : components) {
        for (std::size_t pin = 0; pin < nets.size(); ++pin) {
            if (pinsOfNet[nets[pin]] == 1) {
                throw InvalidCircuit("the pin '" + component.pins[pin].name + "' of " + component.reference +
                                     " is not connected");
            }
        }
    }
}

NodeNames nameNodes(const std::vector<ConnectedComponent>& components)
{
    NodeNames names;
    for (const auto& [component, nets] : components) {
        if (isGround(component)) {
            for (const auto net : nets) {
                names.emplace(net, "0");
            }
        }
    }
    std::size_t next = 1;
    for (const auto& [component, nets] : components) {
        for (const auto net : nets) {
            if (names.emplace(net, std::to_string(next)).second) {
                ++next;
            }
        }
    }
    return names;
}

std::string writeNumber(double value)
{
    std::array<char, 32> buffer{};
    const auto written = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value);
    return {buffer.data(), written.ptr};
}

std::vector<std::string> writeModel(const ConnectedComponent& connected, const NodeNames& nodes,
                                    const contracts::IComponentResolver& resolver)
{
    const auto& component = connected.component;
    const auto descriptor = resolver.resolve(component.library_id);
    if (!descriptor) {
        throw InvalidCircuit("the component '" + component.library_id + "' of " + component.reference +
                             " does not exist");
    }
    std::map<std::string, std::string, std::less<>> values{{"ref", component.reference}};
    for (std::size_t pin = 0; pin < component.pins.size(); ++pin) {
        values.emplace("pin." + component.pins[pin].name, nodes.at(connected.nets[pin]));
    }
    for (const auto& [name, value] : component.parameters) {
        values.emplace("param." + name, writeNumber(value));
    }
    std::vector<std::string> lines;
    for (const auto& line : descriptor->model) {
        lines.push_back(contracts::replacePlaceholders(line, [&](std::string_view name) {
            const auto found = values.find(name);
            return found == values.end() ? std::nullopt : std::optional{found->second};
        }));
    }
    return lines;
}

}

std::map<std::size_t, std::string> nameNets(const contracts::Circuit& circuit)
{
    return nameNodes(connectInReferenceOrder(circuit));
}

std::vector<std::string> compileNetlist(const contracts::Circuit& circuit,
                                        const contracts::IComponentResolver& resolver)
{
    requireSomethingToSimulate(circuit);
    const auto components = connectInReferenceOrder(circuit);
    requireConnectedPins(components);
    const auto nodes = nameNodes(components);
    std::vector<std::string> netlist{"Zener", ".save none", ".options method=gear"};
    for (const auto& component : components) {
        const auto lines = writeModel(component, nodes, resolver);
        netlist.insert(netlist.end(), lines.begin(), lines.end());
    }
    netlist.insert(netlist.end(), {".tran 20u 1e6 0 20u", ".end"});
    return netlist;
}

}
