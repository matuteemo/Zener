#include <zener/schematic/Schematic.hpp>

#include "Movement.hpp"
#include "PinPlacement.hpp"
#include "WireEnd.hpp"

#include <zener/contracts/InvalidFormat.hpp>
#include <zener/contracts/TextComparison.hpp>
#include <zener/schematic/InvalidCircuit.hpp>
#include <zener/schematic/UnknownElement.hpp>

#include <algorithm>
#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace zener::schematic {

namespace {

using contracts::equalIgnoringCase;
using contracts::Point;

constexpr std::string_view letters{"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"};
constexpr std::string_view lettersAndDigits{"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"};

void requireSchema(const contracts::Command& command)
{
    try {
        contracts::toJson(command);
    } catch (const contracts::InvalidFormat& error) {
        throw InvalidCircuit(error.what());
    }
}

void requireNewId(const contracts::Circuit& circuit, const std::string& id)
{
    const auto hasSameId = [&](const auto& element) { return equalIgnoringCase(element.id, id); };
    if (std::ranges::any_of(circuit.components, hasSameId) || std::ranges::any_of(circuit.wires, hasSameId)) {
        throw InvalidCircuit("the identifier '" + id + "' is repeated");
    }
}

void requireReference(const contracts::Circuit& circuit, const std::string& reference, const std::string& ownerId)
{
    if (reference.empty() || letters.find(reference.front()) == std::string_view::npos ||
        reference.find_first_not_of(lettersAndDigits) != std::string::npos) {
        throw InvalidCircuit("the reference '" + reference + "' must be a letter followed by letters or digits");
    }
    if (std::ranges::any_of(circuit.components, [&](const auto& component) {
            return component.id != ownerId && equalIgnoringCase(component.reference, reference);
        })) {
        throw InvalidCircuit("the reference '" + reference + "' is repeated");
    }
}

std::map<std::string, double> completeParameters(std::map<std::string, double> defaults,
                                                 const std::map<std::string, double>& given)
{
    for (const auto& [name, value] : given) {
        const auto parameter = defaults.find(name);
        if (parameter == defaults.end()) {
            throw InvalidCircuit("the parameter '" + name + "' does not exist");
        }
        parameter->second = value;
    }
    return defaults;
}

void requirePositive(const std::map<std::string, double>& parameters,
                     const std::optional<std::vector<std::string>>& positive)
{
    for (const auto& name : positive.value_or(std::vector<std::string>{})) {
        const auto parameter = parameters.find(name);
        if (parameter != parameters.end() && parameter->second <= 0.0) {
            throw InvalidCircuit("the parameter '" + name + "' must be above zero");
        }
    }
}

contracts::Component& requireComponent(contracts::Circuit& circuit, const std::string& id)
{
    const auto component = std::ranges::find_if(
        circuit.components, [&](const auto& candidate) { return equalIgnoringCase(candidate.id, id); });
    if (component == circuit.components.end()) {
        throw UnknownElement("the component '" + id + "' does not exist");
    }
    return *component;
}

void forgetMissingSource(const contracts::Circuit& circuit, std::optional<contracts::ChannelSource>& source)
{
    if (source && std::ranges::none_of(circuit.components, [&](const auto& component) {
            return equalIgnoringCase(component.id, source->component_id);
        })) {
        source.reset();
    }
}

void forgetMissingSources(contracts::Circuit& circuit)
{
    for (auto& component : circuit.components) {
        if (component.oscilloscope) {
            forgetMissingSource(circuit, component.oscilloscope->channel_1.source);
            forgetMissingSource(circuit, component.oscilloscope->channel_2.source);
        }
        if (component.multimeter) {
            forgetMissingSource(circuit, component.multimeter->source);
        }
    }
}

contracts::ComponentDescriptor requireDescriptor(const contracts::IComponentResolver& resolver,
                                                 const std::string& libraryId)
{
    auto descriptor = resolver.resolve(libraryId);
    if (!descriptor) {
        throw InvalidCircuit("the component '" + libraryId + "' does not exist");
    }
    return *std::move(descriptor);
}

template <typename Element>
const Element* findElement(const std::vector<Element>& elements, const std::string& id)
{
    const auto found =
        std::ranges::find_if(elements, [&](const Element& element) { return equalIgnoringCase(element.id, id); });
    return found == elements.end() ? nullptr : &*found;
}

std::set<std::string> requireElements(const contracts::Circuit& circuit, const std::vector<std::string>& ids)
{
    std::set<std::string> found;
    for (const auto& id : ids) {
        if (const auto* component = findElement(circuit.components, id)) {
            found.insert(component->id);
        } else if (const auto* wire = findElement(circuit.wires, id)) {
            found.insert(wire->id);
        } else {
            throw UnknownElement("the element '" + id + "' does not exist");
        }
    }
    return found;
}

void requireSegments(const std::vector<Point>& points)
{
    if (points.size() < 2) {
        throw InvalidCircuit("a wire needs at least two points");
    }
    for (std::size_t index = 1; index < points.size(); ++index) {
        const bool sameX = points[index - 1].x == points[index].x;
        const bool sameY = points[index - 1].y == points[index].y;
        if (sameX == sameY) {
            throw InvalidCircuit("every segment of a wire must be horizontal or vertical and have a length");
        }
    }
}

}

Schematic::Schematic(const contracts::IComponentResolver& componentResolver) : resolver{componentResolver} {}

void Schematic::place(const contracts::PlaceComponent& placement)
{
    requireSchema(placement);
    requireNewId(content, placement.id);
    requireReference(content, placement.reference, placement.id);
    const auto descriptor = requireDescriptor(resolver, placement.library_id);
    auto parameters = completeParameters(descriptor.parameters, placement.parameters);
    requirePositive(parameters, descriptor.positive);
    content.components.push_back({.id = placement.id,
                                  .library_id = placement.library_id,
                                  .reference = placement.reference,
                                  .position = placement.position,
                                  .rotation = placement.rotation,
                                  .parameters = std::move(parameters),
                                  .pins = placePins(descriptor.pins, placement)});
}

void Schematic::add(const contracts::AddWire& addition)
{
    requireSchema(addition);
    requireNewId(content, addition.id);
    requireSegments(addition.points);
    content.wires.push_back({.id = addition.id, .points = addition.points});
}

void Schematic::move(const contracts::MoveElements& movement)
{
    requireSchema(movement);
    content = moveElements(content, requireElements(content, movement.element_ids), movement.offset);
}

void Schematic::move(const contracts::MoveWireEnd& movement)
{
    requireSchema(movement);
    const auto* wire = findElement(content.wires, movement.wire_id);
    if (wire == nullptr) {
        throw UnknownElement("the wire '" + movement.wire_id + "' does not exist");
    }
    const auto index = static_cast<std::size_t>(wire - content.wires.data());
    content.wires[index].points = movement.end == "first"
                                      ? routeWithFirstPointAt(movement.position, index, content)
                                      : routeWithLastPointAt(movement.position, index, content);
}

void Schematic::remove(const contracts::DeleteElements& deletion)
{
    requireSchema(deletion);
    const auto ids = requireElements(content, deletion.element_ids);
    const auto isDeleted = [&](const auto& element) { return ids.contains(element.id); };
    std::erase_if(content.components, isDeleted);
    std::erase_if(content.wires, isDeleted);
    forgetMissingSources(content);
}

void Schematic::change(const contracts::SetParameters& edition)
{
    requireSchema(edition);
    auto& component = requireComponent(content, edition.component_id);
    auto parameters = completeParameters(component.parameters, edition.parameters);
    requirePositive(parameters, requireDescriptor(resolver, component.library_id).positive);
    if (edition.reference) {
        requireReference(content, *edition.reference, component.id);
        component.reference = *edition.reference;
    }
    if (edition.reference_offset) {
        component.reference_offset = edition.reference_offset;
    }
    component.parameters = std::move(parameters);
}

void Schematic::configure(const contracts::ConfigureOscilloscope& configuration)
{
    requireSchema(configuration);
    requireComponent(content, configuration.component_id).oscilloscope = configuration.settings;
}

void Schematic::configure(const contracts::ConfigureMultimeter& configuration)
{
    requireSchema(configuration);
    requireComponent(content, configuration.component_id).multimeter = configuration.settings;
}

const contracts::Circuit& Schematic::circuit() const
{
    return content;
}

}
