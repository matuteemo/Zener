#include "DescriptorValidation.hpp"

#include <zener/contracts/InvalidFormat.hpp>
#include <zener/contracts/Placeholders.hpp>

#include <algorithm>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace zener::library {

namespace {

using contracts::ComponentDescriptor;
using contracts::InvalidFormat;

std::set<std::string, std::less<>> definedPlaceholders(const ComponentDescriptor& descriptor)
{
    std::set<std::string, std::less<>> names{"ref"};
    for (const auto& pin : descriptor.pins) {
        names.insert("pin." + pin.name);
    }
    for (const auto& [name, value] : descriptor.parameters) {
        names.insert("param." + name);
    }
    return names;
}

void validatePins(const ComponentDescriptor& descriptor)
{
    if (descriptor.pins.empty()) {
        throw InvalidFormat("'pins' must not be empty");
    }
    std::set<std::string> names;
    for (const auto& pin : descriptor.pins) {
        if (!names.insert(pin.name).second) {
            throw InvalidFormat("pin '" + pin.name + "' is repeated");
        }
    }
}

void requirePin(const ComponentDescriptor& descriptor, const std::string& list, const std::string& name)
{
    if (std::ranges::find(descriptor.pins, name, &contracts::Pin::name) == descriptor.pins.end()) {
        throw InvalidFormat("'" + list + "' lists the unknown pin '" + name + "'");
    }
}

void requireParameter(const ComponentDescriptor& descriptor, const std::string& list, const std::string& name)
{
    if (!descriptor.parameters.contains(name)) {
        throw InvalidFormat("'" + list + "' lists the unknown parameter '" + name + "'");
    }
}

void validateListedPins(const ComponentDescriptor& descriptor, const std::string& list,
                        const std::optional<std::vector<std::string>>& listed)
{
    for (const auto& name : listed.value_or(std::vector<std::string>{})) {
        requirePin(descriptor, list, name);
    }
}

void validatePositiveParameters(const ComponentDescriptor& descriptor)
{
    for (const auto& name : descriptor.positive.value_or(std::vector<std::string>{})) {
        requireParameter(descriptor, "positive", name);
        if (descriptor.parameters.at(name) <= 0.0) {
            throw InvalidFormat("the default value of '" + name + "' must be above zero");
        }
    }
}

void validateLimit(const ComponentDescriptor& descriptor, const contracts::Limit& limit)
{
    const auto subject = "limit '" + limit.name + "'";
    if (limit.pins.has_value() == limit.vector.has_value()) {
        throw InvalidFormat(subject + " needs either 'pins' or 'vector'");
    }
    if (limit.pins && limit.pins->size() != 2) {
        throw InvalidFormat(subject + " must have two pins");
    }
    if (limit.maximum.has_value() == limit.maximum_parameter.has_value()) {
        throw InvalidFormat(subject + " needs either 'maximum' or 'maximum_parameter'");
    }
    if (limit.maximum && *limit.maximum <= 0.0) {
        throw InvalidFormat("the maximum of " + subject + " must be above zero");
    }
    validateListedPins(descriptor, "limits", limit.pins);
    if (limit.maximum_parameter) {
        requireParameter(descriptor, "limits", *limit.maximum_parameter);
    }
}

void validatePartData(const ComponentDescriptor& descriptor)
{
    for (const auto& limit : descriptor.limits.value_or(std::vector<contracts::Limit>{})) {
        validateLimit(descriptor, limit);
    }
    for (const auto& pad : descriptor.pads.value_or(std::vector<contracts::Pad>{})) {
        requirePin(descriptor, "pads", pad.pin);
    }
    for (const auto& [name, tolerance] : descriptor.tolerances.value_or(std::map<std::string, double>{})) {
        requireParameter(descriptor, "tolerances", name);
    }
}

void validatePlaceholders(const ComponentDescriptor& descriptor)
{
    const auto names = definedPlaceholders(descriptor);
    const auto check = [&](std::string_view text) {
        contracts::replacePlaceholders(text, [&](std::string_view name) {
            return names.contains(name) ? std::optional<std::string>{""} : std::nullopt;
        });
    };
    for (const auto& line : descriptor.model) {
        check(line);
    }
    if (descriptor.control) {
        check(*descriptor.control);
    }
    if (descriptor.wiper) {
        check(*descriptor.wiper);
    }
    if (descriptor.current) {
        check(*descriptor.current);
    }
    if (descriptor.light) {
        check(descriptor.light->source);
    }
    if (descriptor.instrument) {
        std::ranges::for_each(descriptor.instrument->voltages, check);
        std::ranges::for_each(descriptor.instrument->currents, check);
        check(descriptor.instrument->test_source.value_or(""));
    }
    for (const auto& limit : descriptor.limits.value_or(std::vector<contracts::Limit>{})) {
        check(limit.vector.value_or(""));
    }
}

}

void validate(const ComponentDescriptor& descriptor)
{
    validatePins(descriptor);
    validateListedPins(descriptor, "open_pins", descriptor.open_pins);
    validateListedPins(descriptor, "grounded_pins", descriptor.grounded_pins);
    validatePositiveParameters(descriptor);
    validatePartData(descriptor);
    validatePlaceholders(descriptor);
    if (descriptor.light && descriptor.light->nominal_current <= 0.0) {
        throw InvalidFormat("'nominal_current' must be above zero");
    }
}

}
