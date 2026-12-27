#include "JsonFormat.hpp"

#include <zener/contracts/InvalidFormat.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>

namespace zener::contracts::format {

namespace {

[[noreturn]] void reject(const std::string& field, const std::string& reason)
{
    throw InvalidFormat("'" + field + "' " + reason);
}

bool contains(std::initializer_list<const char*> names, const std::string& name)
{
    return std::find(names.begin(), names.end(), name) != names.end();
}

bool isUuid(std::string_view text)
{
    constexpr std::string_view pattern{"xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx"};
    constexpr std::string_view hexadecimalDigits{"0123456789abcdefABCDEF"};
    return std::equal(text.begin(), text.end(), pattern.begin(), pattern.end(), [&](char actual, char expected) {
        return expected == '-' ? actual == '-' : hexadecimalDigits.find(actual) != std::string_view::npos;
    });
}

void requireObject(const json& source, const std::string& field)
{
    if (!source.is_object()) {
        reject(field, "must be an object");
    }
}

}

json parse(std::string_view text)
{
    try {
        return json::parse(text);
    } catch (const json::exception& error) {
        throw InvalidFormat(error.what());
    }
}

std::string print(const json& document)
{
    try {
        constexpr int indentation{2};
        return document.dump(indentation);
    } catch (const json::exception& error) {
        throw InvalidFormat(error.what());
    }
}

void requireArray(const json& source, const std::string& field)
{
    if (!source.is_array()) {
        reject(field, "must be an array");
    }
}

void requireFields(const json& source, const std::string& field, std::initializer_list<const char*> required,
                   std::initializer_list<const char*> optional)
{
    requireObject(source, field);
    for (const auto* name : required) {
        if (!source.contains(name)) {
            reject(name, "is missing in " + field);
        }
    }
    for (const auto& item : source.items()) {
        if (!contains(required, item.key()) && !contains(optional, item.key())) {
            reject(item.key(), "is not a field of " + field);
        }
    }
}

std::int64_t readInteger(const json& source, const std::string& field)
{
    constexpr auto maximum = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
    if (!source.is_number_integer()) {
        reject(field, "must be an integer of 64 bits");
    }
    if (source.is_number_unsigned() && source.get<std::uint64_t>() > maximum) {
        reject(field, "must be an integer of 64 bits");
    }
    return source.get<std::int64_t>();
}

std::int64_t readChoice(const json& source, const std::string& field, std::initializer_list<std::int64_t> choices)
{
    const auto value = readInteger(source, field);
    if (std::find(choices.begin(), choices.end(), value) == choices.end()) {
        reject(field, "does not accept the value " + std::to_string(value));
    }
    return value;
}

double readNumber(const json& source, const std::string& field)
{
    if (!source.is_number() || !std::isfinite(source.get<double>())) {
        reject(field, "must be a finite number");
    }
    return source.get<double>();
}

bool readBoolean(const json& source, const std::string& field)
{
    if (!source.is_boolean()) {
        reject(field, "must be a boolean");
    }
    return source.get<bool>();
}

std::string readString(const json& source, const std::string& field)
{
    if (!source.is_string()) {
        reject(field, "must be a string");
    }
    return source.get<std::string>();
}

std::string readTextChoice(const json& source, const std::string& field, std::initializer_list<const char*> choices)
{
    auto text = readString(source, field);
    if (!contains(choices, text)) {
        reject(field, "does not accept the value '" + text + "'");
    }
    return text;
}

std::string readUuid(const json& source, const std::string& field)
{
    auto text = readString(source, field);
    if (!isUuid(text)) {
        reject(field, "must be a UUID");
    }
    return text;
}

std::string readType(const json& source, const std::string& field)
{
    requireObject(source, field);
    if (!source.contains("type")) {
        reject("type", "is missing in " + field);
    }
    return readString(source.at("type"), "type");
}

std::map<std::string, double> readNumberMap(const json& source, const std::string& field)
{
    requireObject(source, field);
    std::map<std::string, double> values;
    for (const auto& item : source.items()) {
        values.emplace(item.key(), readNumber(item.value(), item.key()));
    }
    return values;
}

}
