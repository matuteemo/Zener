#include <zener/schematic/InvalidCircuit.hpp>
#include <zener/schematic/Schematic.hpp>

#include <cstddef>
#include <utility>
#include <vector>

namespace zener::schematic {

namespace {

using contracts::Circuit;
using contracts::Component;
using contracts::Probe;

void replay(const Component& component, Schematic& schematic)
{
    schematic.place(contracts::PlaceComponent{.id = component.id,
                                              .reference = component.reference,
                                              .library_id = component.library_id,
                                              .position = component.position,
                                              .rotation = component.rotation,
                                              .parameters = component.parameters});
    if (component.reference_offset) {
        schematic.change(
            contracts::SetParameters{.component_id = component.id, .reference_offset = component.reference_offset});
    }
    if (component.oscilloscope) {
        schematic.configure(
            contracts::ConfigureOscilloscope{.component_id = component.id, .settings = *component.oscilloscope});
    }
    if (component.multimeter) {
        schematic.configure(
            contracts::ConfigureMultimeter{.component_id = component.id, .settings = *component.multimeter});
    }
}

void releaseReferences(const std::vector<Probe>& probes, Schematic& schematic)
{
    for (const auto& probe : probes) {
        if (probe.label) {
            schematic.change(contracts::SetProbeLabel{.probe_id = probe.id, .label = probe.id});
        }
    }
}

void replay(const std::vector<Probe>& probes, Schematic& schematic)
{
    for (const auto& probe : probes) {
        schematic.place(contracts::PlaceProbe{
            .id = probe.id, .reference = probe.reference, .position = probe.position, .target = probe.target});
    }
    releaseReferences(probes, schematic);
    for (const auto& probe : probes) {
        if (probe.label) {
            schematic.change(contracts::SetProbeLabel{.probe_id = probe.id, .label = *probe.label});
        }
    }
}

void replay(const Circuit& saved, Schematic& schematic)
{
    for (const auto& component : saved.components) {
        replay(component, schematic);
    }
    for (const auto& wire : saved.wires) {
        schematic.add(contracts::AddWire{.id = wire.id, .points = wire.points});
    }
    if (saved.probes) {
        replay(*saved.probes, schematic);
    }
}

void requireSameCircuit(Circuit saved, const Circuit& rebuilt)
{
    for (std::size_t index = 0; index < saved.components.size(); ++index) {
        auto& component = saved.components[index];
        if (component.pins != rebuilt.components[index].pins) {
            throw InvalidCircuit("the pins of " + component.reference + " are not those of the component '" +
                                 component.library_id + "' of the library");
        }
        const auto& complete = rebuilt.components[index].parameters;
        component.parameters.insert(complete.begin(), complete.end());
    }
    if (saved != rebuilt) {
        throw InvalidCircuit("the saved circuit has elements that cannot be rebuilt");
    }
}

}

void Schematic::restore(const Circuit& saved)
{
    Schematic rebuilt{resolver};
    replay(saved, rebuilt);
    requireSameCircuit(saved, rebuilt.content);
    content = std::move(rebuilt.content);
}

}
