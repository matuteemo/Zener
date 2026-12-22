#include <zener/schematic/Schematic.hpp>

#include "PinPlacement.hpp"

#include <zener/contracts/InvalidFormat.hpp>
#include <zener/schematic/InvalidCircuit.hpp>

#include <algorithm>
#include <cstddef>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace zener::schematic {

namespace {

using contracts::Point;

constexpr std::string_view letters{"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"};
constexpr std::string_view lettersAndDigits{"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"};

char lowerCase(char character)
{
    return character >= 'A' && character <= 'Z' ? static_cast<char>(character - 'A' + 'a') : character;
}

bool equalIgnoringCase(std::string_view left, std::string_view right)
{
    return std::ranges::equal(left, right, {}, lowerCase, lowerCase);
}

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

void requireReference(const contracts::Circuit& circuit, const std::string& reference)
{
    if (reference.empty() || letters.find(reference.front()) == std::string_view::npos ||
        reference.find_first_not_of(lettersAndDigits) != std::string::npos) {
        throw InvalidCircuit("the reference '" + reference + "' must be a letter followed by letters or digits");
    }
    if (std::ranges::any_of(circuit.components, [&](const auto& component) {
            return equalIgnoringCase(component.reference, reference);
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
    requireReference(content, placement.reference);
    const auto descriptor = resolver.resolve(placement.library_id);
    if (!descriptor) {
        throw InvalidCircuit("the component '" + placement.library_id + "' does not exist");
    }
    content.components.push_back({.id = placement.id,
                                  .library_id = placement.library_id,
                                  .reference = placement.reference,
                                  .position = placement.position,
                                  .rotation = placement.rotation,
                                  .parameters = completeParameters(descriptor->parameters, placement.parameters),
                                  .pins = placePins(descriptor->pins, placement)});
}

void Schematic::add(const contracts::AddWire& addition)
{
    requireSchema(addition);
    requireNewId(content, addition.id);
    requireSegments(addition.points);
    content.wires.push_back({.id = addition.id, .points = addition.points});
}

const contracts::Circuit& Schematic::circuit() const
{
    return content;
}

}
