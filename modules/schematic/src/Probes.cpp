#include "Probes.hpp"

#include "Checks.hpp"

#include <zener/schematic/InvalidCircuit.hpp>
#include <zener/schematic/UnknownElement.hpp>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace zener::schematic {

namespace {

using contracts::Circuit;
using contracts::ComponentPin;
using contracts::equalIgnoringCase;
using contracts::Point;
using contracts::Probe;

constexpr std::size_t longestLabel = 40;

std::vector<Probe>& probesOf(Circuit& circuit)
{
    return circuit.probes ? *circuit.probes : circuit.probes.emplace();
}

Probe& requireProbe(Circuit& circuit, const std::string& id)
{
    auto& probes = probesOf(circuit);
    const auto* probe = findElement(probes, id);
    if (probe == nullptr) {
        throw UnknownElement("the probe '" + id + "' does not exist");
    }
    return probes[static_cast<std::size_t>(probe - probes.data())];
}

void requireOnePlace(const std::optional<Point>& position, const std::optional<ComponentPin>& target)
{
    if (position.has_value() == target.has_value()) {
        throw InvalidCircuit("a probe needs either a position or a target");
    }
}

ComponentPin requireMeasuredPin(const Circuit& circuit, const ComponentPin& target,
                                const contracts::IComponentResolver& resolver)
{
    const auto* component = findElement(circuit.components, target.component_id);
    if (component == nullptr) {
        throw UnknownElement("the component '" + target.component_id + "' does not exist");
    }
    if (std::ranges::find(component->pins, target.pin, &contracts::Pin::name) == component->pins.end()) {
        throw InvalidCircuit("the pin '" + target.pin + "' does not exist in " + component->reference);
    }
    const auto descriptor = resolver.resolve(component->library_id);
    if (!descriptor || !descriptor->current) {
        throw InvalidCircuit("the current of " + component->reference + " cannot be measured");
    }
    return {.component_id = component->id, .pin = target.pin};
}

void requireFreeName(const std::vector<Probe>& probes, const std::string& name, const std::string& ownerId)
{
    if (std::ranges::any_of(probes, [&](const Probe& probe) {
            return probe.id != ownerId && equalIgnoringCase(probe.label.value_or(probe.reference), name);
        })) {
        throw InvalidCircuit("another probe has the name '" + name + "'");
    }
}

void requireFreeReference(const std::vector<Probe>& probes, const std::string& reference)
{
    if (std::ranges::any_of(probes,
                            [&](const Probe& probe) { return equalIgnoringCase(probe.reference, reference); })) {
        throw InvalidCircuit("the reference '" + reference + "' is repeated");
    }
}

bool startsACharacter(char byte)
{
    return (static_cast<unsigned char>(byte) & 0xC0U) != 0x80U;
}

bool isControl(char byte)
{
    const auto value = static_cast<unsigned char>(byte);
    return value < 0x20U || value == 0x7FU;
}

void requireLabelFormat(const std::string& label)
{
    if (label.find_first_not_of(' ') == std::string::npos || std::ranges::any_of(label, isControl) ||
        std::cmp_greater(std::ranges::count_if(label, startsACharacter), longestLabel)) {
        throw InvalidCircuit("a label needs one line of text with up to " + std::to_string(longestLabel) +
                             " characters");
    }
}

}

void placeProbe(Circuit& circuit, const contracts::PlaceProbe& placement,
                const contracts::IComponentResolver& resolver)
{
    requireNewId(circuit, placement.id);
    requireReferenceFormat(placement.reference);
    requireOnePlace(placement.position, placement.target);
    Probe probe{.id = placement.id, .reference = placement.reference, .position = placement.position};
    if (placement.target) {
        probe.target = requireMeasuredPin(circuit, *placement.target, resolver);
    }
    if (circuit.probes) {
        requireFreeReference(*circuit.probes, placement.reference);
        requireFreeName(*circuit.probes, placement.reference, placement.id);
    }
    probesOf(circuit).push_back(std::move(probe));
}

void moveProbe(Circuit& circuit, const contracts::MoveProbe& movement, const contracts::IComponentResolver& resolver)
{
    requireOnePlace(movement.position, movement.target);
    auto& probe = requireProbe(circuit, movement.probe_id);
    if (probe.position.has_value() != movement.position.has_value()) {
        throw InvalidCircuit("a probe cannot change between voltage and current");
    }
    if (movement.target) {
        probe.target = requireMeasuredPin(circuit, *movement.target, resolver);
    }
    probe.position = movement.position;
}

void labelProbe(Circuit& circuit, const contracts::SetProbeLabel& edition)
{
    auto& probe = requireProbe(circuit, edition.probe_id);
    if (!edition.label.empty()) {
        requireLabelFormat(edition.label);
    }
    requireFreeName(*circuit.probes, edition.label.empty() ? probe.reference : edition.label, probe.id);
    probe.label = edition.label.empty() ? std::nullopt : std::optional{edition.label};
}

void forgetProbesOfMissingComponents(Circuit& circuit)
{
    if (!circuit.probes) {
        return;
    }
    std::erase_if(*circuit.probes, [&](const Probe& probe) {
        return probe.target && findElement(circuit.components, probe.target->component_id) == nullptr;
    });
    if (circuit.probes->empty()) {
        circuit.probes.reset();
    }
}

}
