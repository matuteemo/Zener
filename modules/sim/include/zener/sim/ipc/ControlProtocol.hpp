#pragma once

#include <zener/sim/ipc/ProtocolVersion.hpp>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace zener::sim::ipc {

enum class Mode : std::uint8_t { Accurate, RealTime };

enum class Quantity : std::uint8_t { Voltage, Current, Power };

struct Limit {
    Quantity quantity{Quantity::Voltage};
    std::string signal{};
    std::string reference{};
    double maximum{0.0};
    bool eitherSign{false};

    bool operator==(const Limit&) const = default;
};

struct Start {
    std::vector<std::string> netlist;
    std::vector<std::string> channels{};
    Mode mode{Mode::Accurate};
    double reducedInterval{0.0};
    std::vector<std::string> fullChannels{};
    std::vector<Limit> limits{};

    bool operator==(const Start&) const = default;
};

struct Pause {
    bool operator==(const Pause&) const = default;
};

struct Resume {
    bool operator==(const Resume&) const = default;
};

struct SetInput {
    std::string source;
    double value{0.0};
};

struct SetFullChannels {
    std::vector<std::string> channels;

    bool operator==(const SetFullChannels&) const = default;
};

struct Stop {
    bool operator==(const Stop&) const = default;
};

struct Error {
    std::string message;

    bool operator==(const Error&) const = default;
};

struct Channel {
    std::uint32_t id{0};
    std::string name;

    bool operator==(const Channel&) const = default;
};

struct ChannelTable {
    std::vector<Channel> channels;

    bool operator==(const ChannelTable&) const = default;
};

struct Overload {
    std::uint32_t limit{0};
    double timeSeconds{0.0};
    double value{0.0};

    bool operator==(const Overload&) const = default;
};

using ControlMessage = std::variant<Start, Pause, Resume, SetInput, SetFullChannels, Stop, Error, ChannelTable,
                                    Overload>;

class InvalidMessage : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

std::string encode(const ControlMessage& message);
ControlMessage decode(std::string_view text);

}
