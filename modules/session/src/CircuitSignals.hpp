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

namespace zener::session {

using MeasuredSignal = std::optional<contracts::FullSignal>;

class CircuitSignals {
public:
    CircuitSignals(const contracts::Circuit& measuredCircuit, const contracts::IComponentResolver& componentResolver);

    MeasuredSignal observe(const std::optional<contracts::ChannelSource>& source,
                           const contracts::FullSignal& wired) const;

private:
    MeasuredSignal voltageOf(const contracts::ChannelSource& source) const;

    const contracts::Circuit& circuit;
    const contracts::IComponentResolver& resolver;
    contracts::CircuitNets nets;
    std::map<std::size_t, std::string> names;
    std::set<std::size_t> grounded;
};

}
