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

void requireSomethingToSimulate(const contracts::Circuit& circuit, const contracts::IComponentResolver& resolver)
{
    const auto providesGround = [&](const Component& component) {
        const auto descriptor = resolver.resolve(component.library_id);
        return isGround(component) || (descriptor && descriptor->provides_ground.value_or(false));
    };
    if (std::ranges::none_of(circuit.components, providesGround)) {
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

bool lists(const std::optional<std::vector<std::string>>& names, const std::string& name)
{
    return names && std::ranges::find(*names, name) != names->end();
}

std::map<std::size_t, std::size_t> countPins(const std::vector<ConnectedComponent>& components)
{
    std::map<std::size_t, std::size_t> pinsOfNet;
    for (const auto& [component, nets] : components) {
        for (const auto net : nets) {
            ++pinsOfNet[net];
        }
    }
    return pinsOfNet;
}

std::set<std::size_t> groundUnconnectedPins(const std::vector<ConnectedComponent>& components,
                                            const contracts::IComponentResolver& resolver)
{
    const auto pinsOfNet = countPins(components);
    std::set<std::size_t> grounded;
    for (const auto& [component, nets] : components) {
        const auto descriptor = resolver.resolve(component.library_id);
        for (std::size_t pin = 0; pin < nets.size(); ++pin) {
            if (descriptor && pinsOfNet.at(nets[pin]) == 1 && lists(descriptor->grounded_pins, component.pins[pin].name)) {
                grounded.insert(nets[pin]);
            }
        }
    }
    return grounded;
}

void requireConnectedPins(const std::vector<ConnectedComponent>& components,
                          const contracts::IComponentResolver& resolver)
{
    const auto pinsOfNet = countPins(components);
    for (const auto& [component, nets] : components) {
        const auto descriptor = resolver.resolve(component.library_id);
        for (std::size_t pin = 0; pin < nets.size(); ++pin) {
            const auto& name = component.pins[pin].name;
            const bool canStayOpen =
                descriptor && (lists(descriptor->open_pins, name) || lists(descriptor->grounded_pins, name));
            if (pinsOfNet.at(nets[pin]) == 1 && !canStayOpen) {
                throw InvalidCircuit("the pin '" + name + "' of " + component.reference + " is not connected");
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

using Values = std::map<std::string, std::string, std::less<>>;

contracts::ComponentDescriptor describe(const Component& component, const contracts::IComponentResolver& resolver)
{
    auto descriptor = resolver.resolve(component.library_id);
    if (!descriptor) {
        throw InvalidCircuit("the component '" + component.library_id + "' of " + component.reference +
                             " does not exist");
    }
    return std::move(*descriptor);
}

Values valuesOf(const ConnectedComponent& connected, const NodeNames& nodes,
                const contracts::ComponentDescriptor& descriptor)
{
    const auto& component = connected.component;
    Values values{{"ref", component.reference}};
    for (std::size_t pin = 0; pin < component.pins.size(); ++pin) {
        values.emplace("pin." + component.pins[pin].name, nodes.at(connected.nets[pin]));
    }
    for (const auto& [name, value] : component.parameters) {
        values.emplace("param." + name, writeNumber(value));
    }
    for (const auto& [name, value] : descriptor.parameters) {
        values.emplace("param." + name, writeNumber(value));
    }
    return values;
}

std::string fill(const std::string& text, const Values& values)
{
    return contracts::replacePlaceholders(text, [&](std::string_view name) {
        const auto found = values.find(name);
        return found == values.end() ? std::nullopt : std::optional{found->second};
    });
}

std::vector<std::string> writeModel(const ConnectedComponent& connected, const NodeNames& nodes,
                                    const contracts::IComponentResolver& resolver)
{
    const auto descriptor = describe(connected.component, resolver);
    const auto values = valuesOf(connected, nodes, descriptor);
    std::vector<std::string> lines;
    for (const auto& line : descriptor.model) {
        lines.push_back(fill(line, values));
    }
    if (descriptor.limits) {
        for (const auto& limit : *descriptor.limits) {
            if (limit.vector) {
                lines.push_back(".save " + fill(*limit.vector, values));
            }
        }
    }
    return lines;
}

double maximumOf(const contracts::Limit& limit, const Component& component,
                 const contracts::ComponentDescriptor& descriptor)
{
    if (limit.maximum) {
        return *limit.maximum;
    }
    const auto edited = component.parameters.find(*limit.maximum_parameter);
    return edited == component.parameters.end() ? descriptor.parameters.at(*limit.maximum_parameter) : edited->second;
}

NodeNames nodesOf(const std::vector<ConnectedComponent>& components, const contracts::IComponentResolver& resolver)
{
    auto nodes = nameNodes(components);
    for (const auto net : groundUnconnectedPins(components, resolver)) {
        nodes[net] = "0";
    }
    return nodes;
}

}

std::map<std::size_t, std::string> nameNets(const contracts::Circuit& circuit)
{
    return nameNodes(connectInReferenceOrder(circuit));
}

std::set<std::size_t> findGroundedNets(const contracts::Circuit& circuit, const contracts::IComponentResolver& resolver)
{
    return groundUnconnectedPins(connectInReferenceOrder(circuit), resolver);
}

std::vector<std::string> compileNetlist(const contracts::Circuit& circuit,
                                        const contracts::IComponentResolver& resolver, double maximumStep)
{
    requireSomethingToSimulate(circuit, resolver);
    const auto components = connectInReferenceOrder(circuit);
    requireConnectedPins(components, resolver);
    const auto nodes = nodesOf(components, resolver);
    std::vector<std::string> netlist{"Zener", ".save none", ".options method=gear reltol=1e-5"};
    for (const auto& component : components) {
        const auto lines = writeModel(component, nodes, resolver);
        netlist.insert(netlist.end(), lines.begin(), lines.end());
    }
    const auto step = maximumStep < longestStep ? writeNumber(maximumStep) : std::string{"20u"};
    netlist.insert(netlist.end(), {".tran " + step + " 1e6 0 " + step, ".end"});
    return netlist;
}

std::vector<contracts::WatchedLimit> compileLimits(const contracts::Circuit& circuit,
                                                   const contracts::IComponentResolver& resolver)
{
    const auto components = connectInReferenceOrder(circuit);
    const auto nodes = nodesOf(components, resolver);
    std::vector<contracts::WatchedLimit> watched;
    for (const auto& connected : components) {
        const auto descriptor = describe(connected.component, resolver);
        const auto values = valuesOf(connected, nodes, descriptor);
        for (const auto& limit : descriptor.limits.value_or(std::vector<contracts::Limit>{})) {
            const auto nodeOf = [&](std::size_t pin) { return values.at("pin." + limit.pins->at(pin)); };
            watched.push_back({.componentId = connected.component.id,
                               .name = limit.name,
                               .quantity = limit.quantity,
                               .signal = limit.vector ? fill(*limit.vector, values) : nodeOf(0),
                               .reference = limit.vector ? std::string{} : nodeOf(1),
                               .maximum = maximumOf(limit, connected.component, descriptor),
                               .eitherSign = limit.either_sign.value_or(false)});
        }
    }
    return watched;
}

}
