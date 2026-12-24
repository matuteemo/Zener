#include "ControlValidation.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <unordered_set>

namespace zener::sim::ipc {

void validate(const Start& message)
{
    if (message.netlist.empty()) {
        throw InvalidMessage("start needs a netlist");
    }
    if (std::ranges::any_of(message.channels, &std::string::empty)) {
        throw InvalidMessage("a selected channel needs a name");
    }
    if (!std::isfinite(message.reducedInterval) || message.reducedInterval < 0.0) {
        throw InvalidMessage("the reduced interval must be zero or above");
    }
    validate(SetFullChannels{message.fullChannels});
    for (const auto& limit : message.limits) {
        if (limit.signal.empty() || !std::isfinite(limit.maximum) || limit.maximum <= 0.0) {
            throw InvalidMessage("a limit needs a signal and a finite maximum above zero");
        }
    }
}

void validate(const SetFullChannels& message)
{
    if (std::ranges::any_of(message.channels, &std::string::empty)) {
        throw InvalidMessage("a full-rate channel needs a name");
    }
}

void validate(const SetInput& message)
{
    if (message.source.empty()) {
        throw InvalidMessage("set_input needs a source name");
    }
    if (!std::isfinite(message.value)) {
        throw InvalidMessage("set_input needs a finite value");
    }
}

void validate(const Overload& message)
{
    if (!std::isfinite(message.timeSeconds) || !std::isfinite(message.value)) {
        throw InvalidMessage("an overload needs a finite time and value");
    }
}

void validate(const ChannelTable& message)
{
    if (message.channels.empty()) {
        throw InvalidMessage("the channel table is empty");
    }
    std::unordered_set<std::uint32_t> ids;
    for (const auto& channel : message.channels) {
        if (channel.name.empty()) {
            throw InvalidMessage("a channel needs a name");
        }
        if (!ids.insert(channel.id).second) {
            throw InvalidMessage("channel id " + std::to_string(channel.id) + " is repeated");
        }
    }
}

}
