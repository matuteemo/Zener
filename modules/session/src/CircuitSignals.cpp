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

MeasuredSignal CircuitSignals::observe(const ObservedSource& observed, const contracts::FullSignal& wired) const
{
    if (observed.probeId) {
        return measuredBy(*observed.probeId);
    }
    if (!observed.source) {
        return CircuitSignal{.signal = wired};
    }
    return observed.source->pin ? voltageOf(*observed.source)
                                : currentOf(observed.source->component_id, std::nullopt);
}

MeasuredSignal CircuitSignals::measuredBy(const std::string& probeId) const
{
    if (!circuit.probes) {
        return NoSignal{};
    }
    const auto probe = std::ranges::find_if(*circuit.probes, [&](const auto& candidate) {
        return contracts::equalIgnoringCase(candidate.id, probeId);
    });
    if (probe == circuit.probes->end()) {
        return NoSignal{};
    }
    if (probe->target) {
        return currentOf(probe->target->component_id, probe->target->pin);
    }
    const auto net = nets.probes[static_cast<std::size_t>(probe - circuit.probes->begin())];
    return net ? voltageOn(*net) : NoSignal{};
}

MeasuredSignal CircuitSignals::voltageOf(const contracts::ChannelSource& source) const
{
    for (std::size_t index = 0; index < circuit.components.size(); ++index) {
        const auto& component = circuit.components[index];
        if (contracts::equalIgnoringCase(component.id, source.component_id)) {
            const auto pin = std::ranges::find(component.pins, *source.pin, &contracts::Pin::name);
            return voltageOn(nets.componentPins[index].at(static_cast<std::size_t>(pin - component.pins.begin())));
        }
    }
    return NoSignal{};
}

MeasuredSignal CircuitSignals::voltageOn(std::size_t net) const
{
    const auto name = names.find(net);
    if (name == names.end()) {
        return NoSignal{};
    }
    if (name->second == "0" || grounded.contains(net)) {
        return GroundSignal{};
    }
    return CircuitSignal{.signal = {.name = name->second, .isCurrent = false}};
}

MeasuredSignal CircuitSignals::currentOf(const std::string& componentId,
                                         const std::optional<std::string>& enteredPin) const
{
    const auto component = std::ranges::find_if(circuit.components, [&](const auto& candidate) {
        return contracts::equalIgnoringCase(candidate.id, componentId);
    });
    const auto descriptor = resolver.resolve(component->library_id);
    return CircuitSignal{.signal = {.name = sourceName(descriptor->current.value(), *component), .isCurrent = true},
                         .isInverted = enteredPin && *enteredPin != component->pins.front().name};
}

}
