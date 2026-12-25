#pragma once

#include <zener/contracts/CircuitNets.hpp>
#include <zener/contracts/Formats.hpp>
#include <zener/contracts/IComponentResolver.hpp>
#include <zener/contracts/ISimulator.hpp>

#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <variant>

namespace zener::session {

struct NoSignal {
    bool operator==(const NoSignal&) const = default;
};

struct GroundSignal {
    bool operator==(const GroundSignal&) const = default;
};

struct CircuitSignal {
    contracts::FullSignal signal{};
    bool isInverted{false};

    bool operator==(const CircuitSignal&) const = default;
};

using MeasuredSignal = std::variant<NoSignal, GroundSignal, CircuitSignal>;

struct ObservedSource {
    std::optional<contracts::ChannelSource> source{};
    std::optional<std::string> probeId{};
};

class CircuitSignals {
public:
    CircuitSignals(const contracts::Circuit& measuredCircuit, const contracts::IComponentResolver& componentResolver);

    MeasuredSignal observe(const ObservedSource& observed, const contracts::FullSignal& wired) const;

private:
    MeasuredSignal measuredBy(const std::string& probeId) const;
    MeasuredSignal voltageOf(const contracts::ChannelSource& source) const;
    MeasuredSignal voltageOn(std::size_t net) const;
    MeasuredSignal currentOf(const std::string& componentId, const std::optional<std::string>& enteredPin) const;

    const contracts::Circuit& circuit;
    const contracts::IComponentResolver& resolver;
    contracts::CircuitNets nets;
    std::map<std::size_t, std::string> names;
    std::set<std::size_t> grounded;
};

}
