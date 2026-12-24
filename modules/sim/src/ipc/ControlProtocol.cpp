#include <zener/sim/ipc/ControlProtocol.hpp>

#include "ControlValidation.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace zener::sim::ipc {

namespace {

using nlohmann::json;

constexpr std::array<std::pair<Mode, std::string_view>, 2> modeNames{{
    {Mode::Accurate, "accurate"},
    {Mode::RealTime, "real_time"},
}};

constexpr std::array<std::pair<Quantity, std::string_view>, 3> quantityNames{{
    {Quantity::Voltage, "voltage"},
    {Quantity::Current, "current"},
    {Quantity::Power, "power"},
}};

std::string_view nameOf(Quantity quantity)
{
    for (const auto& [candidate, name] : quantityNames) {
        if (candidate == quantity) {
            return name;
        }
    }
    throw InvalidMessage("unknown quantity");
}

Quantity quantityNamed(std::string_view text)
{
    for (const auto& [quantity, name] : quantityNames) {
        if (name == text) {
            return quantity;
        }
    }
    throw InvalidMessage("unknown quantity '" + std::string(text) + "'");
}

std::string_view nameOf(Mode mode)
{
    for (const auto& [candidate, name] : modeNames) {
        if (candidate == mode) {
            return name;
        }
    }
    throw InvalidMessage("unknown simulation mode");
}

Mode modeNamed(std::string_view text)
{
    for (const auto& [mode, name] : modeNames) {
        if (name == text) {
            return mode;
        }
    }
    throw InvalidMessage("unknown simulation mode '" + std::string(text) + "'");
}

json toJson(const Limit& limit)
{
    return {{"quantity", nameOf(limit.quantity)},
            {"signal", limit.signal},
            {"reference", limit.reference},
            {"maximum", limit.maximum},
            {"either_sign", limit.eitherSign}};
}

json toJson(const Start& message)
{
    validate(message);
    json limits = json::array();
    std::ranges::transform(message.limits, std::back_inserter(limits), [](const Limit& limit) { return toJson(limit); });
    return {{"type", "start"},
            {"version", protocolVersion},
            {"netlist", message.netlist},
            {"channels", message.channels},
            {"mode", nameOf(message.mode)},
            {"reduced_interval", message.reducedInterval},
            {"full_channels", message.fullChannels},
            {"limits", std::move(limits)}};
}

json toJson(const Pause&)
{
    return {{"type", "pause"}};
}

json toJson(const Resume&)
{
    return {{"type", "resume"}};
}

json toJson(const SetInput& message)
{
    validate(message);
    return {{"type", "set_input"}, {"source", message.source}, {"value", message.value}};
}

json toJson(const SetFullChannels& message)
{
    validate(message);
    return {{"type", "set_full_channels"}, {"channels", message.channels}};
}

json toJson(const Stop&)
{
    return {{"type", "stop"}};
}

json toJson(const Error& message)
{
    return {{"type", "error"}, {"message", message.message}};
}

json toJson(const ChannelTable& message)
{
    validate(message);
    json channels = json::array();
    for (const auto& channel : message.channels) {
        channels.push_back({{"id", channel.id}, {"name", channel.name}});
    }
    return {{"type", "channels"}, {"channels", std::move(channels)}};
}

json toJson(const Overload& message)
{
    validate(message);
    return {{"type", "overload"}, {"limit", message.limit}, {"time", message.timeSeconds}, {"value", message.value}};
}

void requireFields(const json& object, std::initializer_list<const char*> fields)
{
    if (object.size() != fields.size()) {
        throw InvalidMessage("the message has missing or unexpected fields");
    }
    for (const char* field : fields) {
        if (!object.contains(field)) {
            throw InvalidMessage(std::string("the message has no '") + field + "' field");
        }
    }
}

std::string textField(const json& object, const char* field)
{
    const auto& value = object.at(field);
    if (!value.is_string()) {
        throw InvalidMessage(std::string("'") + field + "' must be a string");
    }
    return value.get<std::string>();
}

double numberField(const json& object, const char* field)
{
    const auto& value = object.at(field);
    if (!value.is_number()) {
        throw InvalidMessage(std::string("'") + field + "' must be a number");
    }
    return value.get<double>();
}

void checkVersion(const json& version)
{
    if (!version.is_number_integer()) {
        throw InvalidMessage("'version' must be an integer");
    }
    if (version.get<std::int64_t>() != protocolVersion) {
        throw ProtocolMismatch("the peer speaks protocol version " + version.dump());
    }
}

std::vector<std::string> textListField(const json& object, const char* field)
{
    const auto& values = object.at(field);
    if (!values.is_array()) {
        throw InvalidMessage(std::string("'") + field + "' must be an array");
    }
    std::vector<std::string> texts;
    for (const auto& value : values) {
        if (!value.is_string()) {
            throw InvalidMessage(std::string("every element of '") + field + "' must be a string");
        }
        texts.push_back(value.get<std::string>());
    }
    return texts;
}

std::uint32_t identifierField(const json& object, const char* field)
{
    const auto& id = object.at(field);
    if (!id.is_number_unsigned() || id.get<std::uint64_t>() > std::numeric_limits<std::uint32_t>::max()) {
        throw InvalidMessage(std::string("'") + field + "' must be an unsigned 32-bit integer");
    }
    return static_cast<std::uint32_t>(id.get<std::uint64_t>());
}

Limit decodeLimit(const json& object)
{
    if (!object.is_object()) {
        throw InvalidMessage("every limit must be an object");
    }
    requireFields(object, {"quantity", "signal", "reference", "maximum", "either_sign"});
    if (!object.at("either_sign").is_boolean()) {
        throw InvalidMessage("'either_sign' must be true or false");
    }
    return {quantityNamed(textField(object, "quantity")), textField(object, "signal"), textField(object, "reference"),
            numberField(object, "maximum"), object.at("either_sign").get<bool>()};
}

std::vector<Limit> limitsField(const json& object)
{
    const auto& values = object.at("limits");
    if (!values.is_array()) {
        throw InvalidMessage("'limits' must be an array");
    }
    std::vector<Limit> limits;
    std::ranges::transform(values, std::back_inserter(limits), decodeLimit);
    return limits;
}

ControlMessage decodeStart(const json& object)
{
    if (object.contains("version")) {
        checkVersion(object.at("version"));
    }
    requireFields(object, {"type", "version", "netlist", "channels", "mode", "reduced_interval", "full_channels",
                           "limits"});
    const Start message{textListField(object, "netlist"), textListField(object, "channels"),
                        modeNamed(textField(object, "mode")), numberField(object, "reduced_interval"),
                        textListField(object, "full_channels"), limitsField(object)};
    validate(message);
    return message;
}

ControlMessage decodePause(const json& object)
{
    requireFields(object, {"type"});
    return Pause{};
}

ControlMessage decodeResume(const json& object)
{
    requireFields(object, {"type"});
    return Resume{};
}

ControlMessage decodeSetInput(const json& object)
{
    requireFields(object, {"type", "source", "value"});
    const SetInput message{textField(object, "source"), numberField(object, "value")};
    validate(message);
    return message;
}

ControlMessage decodeSetFullChannels(const json& object)
{
    requireFields(object, {"type", "channels"});
    const SetFullChannels message{textListField(object, "channels")};
    validate(message);
    return message;
}

ControlMessage decodeStop(const json& object)
{
    requireFields(object, {"type"});
    return Stop{};
}

ControlMessage decodeError(const json& object)
{
    requireFields(object, {"type", "message"});
    return Error{textField(object, "message")};
}

Channel decodeChannel(const json& object)
{
    if (!object.is_object()) {
        throw InvalidMessage("every channel must be an object");
    }
    requireFields(object, {"id", "name"});
    return Channel{identifierField(object, "id"), textField(object, "name")};
}

ControlMessage decodeChannelTable(const json& object)
{
    requireFields(object, {"type", "channels"});
    const auto& channels = object.at("channels");
    if (!channels.is_array()) {
        throw InvalidMessage("'channels' must be an array");
    }
    ChannelTable message;
    for (const auto& channel : channels) {
        message.channels.push_back(decodeChannel(channel));
    }
    validate(message);
    return message;
}

ControlMessage decodeOverload(const json& object)
{
    requireFields(object, {"type", "limit", "time", "value"});
    const Overload message{identifierField(object, "limit"), numberField(object, "time"), numberField(object, "value")};
    validate(message);
    return message;
}

using Decoder = ControlMessage (*)(const json&);

constexpr std::array<std::pair<std::string_view, Decoder>, 9> decoders{{
    {"start", decodeStart},
    {"pause", decodePause},
    {"resume", decodeResume},
    {"set_input", decodeSetInput},
    {"set_full_channels", decodeSetFullChannels},
    {"stop", decodeStop},
    {"error", decodeError},
    {"channels", decodeChannelTable},
    {"overload", decodeOverload},
}};

ControlMessage decodeObject(const json& object)
{
    if (!object.is_object()) {
        throw InvalidMessage("a control message must be a JSON object");
    }
    const auto type = object.contains("type") ? textField(object, "type") : std::string{};
    for (const auto& [name, decoder] : decoders) {
        if (name == type) {
            return decoder(object);
        }
    }
    throw InvalidMessage("unknown control message type '" + type + "'");
}

}

std::string encode(const ControlMessage& message)
{
    try {
        return std::visit([](const auto& alternative) { return toJson(alternative).dump(); }, message);
    } catch (const json::exception& error) {
        throw InvalidMessage(error.what());
    }
}

ControlMessage decode(std::string_view text)
{
    try {
        const auto object = json::parse(text, nullptr, false);
        if (object.is_discarded()) {
            throw InvalidMessage("the control message is not valid JSON");
        }
        return decodeObject(object);
    } catch (const json::exception& error) {
        throw InvalidMessage(error.what());
    }
}

}
