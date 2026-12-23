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
