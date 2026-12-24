#include "CircuitSignals.hpp"

#include "ComponentNames.hpp"

#include <zener/contracts/TextComparison.hpp>
#include <zener/schematic/Connectivity.hpp>
#include <zener/schematic/NetlistCompiler.hpp>

#include <algorithm>

namespace zener::session {

CircuitSignals::CircuitSignals(const contracts::Circuit& measuredCircuit,
                               const contracts::IComponentResolver& componentResolver)
    : circuit{measuredCircuit}, resolver{componentResolver}, nets{schematic::findNets(circuit)},
      names{schematic::nameNets(circuit)}, grounded{schematic::findGroundedNets(circuit, resolver)}
{
}

MeasuredSignal CircuitSignals::observe(const std::optional<contracts::ChannelSource>& source,
                                       const contracts::FullSignal& wired) const
{
    if (!source) {
        return wired;
    }
    if (source->pin) {
        return voltageOf(*source);
    }
    const auto component = std::ranges::find_if(circuit.components, [&](const auto& candidate) {
        return contracts::equalIgnoringCase(candidate.id, source->component_id);
    });
    const auto descriptor = resolver.resolve(component->library_id);
    return contracts::FullSignal{.name = sourceName(descriptor->current.value(), *component), .isCurrent = true};
}

MeasuredSignal CircuitSignals::voltageOf(const contracts::ChannelSource& source) const
{
    for (std::size_t index = 0; index < circuit.components.size(); ++index) {
        const auto& component = circuit.components[index];
        if (!contracts::equalIgnoringCase(component.id, source.component_id)) {
            continue;
        }
        const auto pin = std::ranges::find(component.pins, *source.pin, &contracts::Pin::name);
        const auto net = nets.componentPins[index].at(static_cast<std::size_t>(pin - component.pins.begin()));
        const auto& name = names.at(net);
        if (name != "0" && !grounded.contains(net)) {
            return contracts::FullSignal{.name = name, .isCurrent = false};
        }
    }
    return std::nullopt;
}

}
