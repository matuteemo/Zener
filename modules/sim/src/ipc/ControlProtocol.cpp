#include <zener/sim/ipc/ControlProtocol.hpp>

#include "ControlValidation.hpp"

#include <nlohmann/json.hpp>

#include <array>
#include <cstdint>
#include <initializer_list>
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

json toJson(const Start& message)
{
    validate(message);
    return {{"type", "start"},
            {"version", protocolVersion},
            {"netlist", message.netlist},
            {"channels", message.channels},
            {"mode", nameOf(message.mode)},
            {"reduced_interval", message.reducedInterval},
            {"full_channels", message.fullChannels}};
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

ControlMessage decodeStart(const json& object)
{
    if (object.contains("version")) {
        checkVersion(object.at("version"));
    }
    requireFields(object, {"type", "version", "netlist", "channels", "mode", "reduced_interval", "full_channels"});
    const Start message{textListField(object, "netlist"), textListField(object, "channels"),
                        modeNamed(textField(object, "mode")), numberField(object, "reduced_interval"),
                        textListField(object, "full_channels")};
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
    const auto& id = object.at("id");
    if (!id.is_number_unsigned() || id.get<std::uint64_t>() > std::numeric_limits<std::uint32_t>::max()) {
        throw InvalidMessage("a channel id must be an unsigned 32-bit integer");
    }
    return Channel{static_cast<std::uint32_t>(id.get<std::uint64_t>()), textField(object, "name")};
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

using Decoder = ControlMessage (*)(const json&);

constexpr std::array<std::pair<std::string_view, Decoder>, 8> decoders{{
    {"start", decodeStart},
    {"pause", decodePause},
    {"resume", decodeResume},
    {"set_input", decodeSetInput},
    {"set_full_channels", decodeSetFullChannels},
    {"stop", decodeStop},
    {"error", decodeError},
    {"channels", decodeChannelTable},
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
