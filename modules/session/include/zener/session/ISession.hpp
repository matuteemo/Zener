#pragma once

#include <zener/contracts/CircuitNets.hpp>
#include <zener/contracts/Formats.hpp>
#include <zener/contracts/ISimulator.hpp>

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace zener::session {

using Sample = contracts::Sample;

struct NetVoltage {
    std::size_t net{};

    bool operator==(const NetVoltage&) const = default;
};

struct ComponentCurrent {
    std::string componentId{};

    bool operator==(const ComponentCurrent&) const = default;
};

using Signal = std::variant<NetVoltage, ComponentCurrent>;

struct CommandResult {
    std::string code{};
    std::string message{};

    bool ok() const noexcept { return code.empty(); }
};

struct SimulationView {
    contracts::SimulationState state{contracts::SimulationState::Stopped};
    double percentRealTime{};
    std::string lastError{};
    std::map<std::string, bool> switchClosed{};
    std::map<std::string, double> wiperPosition{};
    std::map<std::string, double> brightness{};

    bool operator==(const SimulationView&) const = default;
};

enum class Event { CircuitChanged, SimulationStateChanged, SwitchChanged, WiperMoved };

using Subscription = std::shared_ptr<void>;

class ISession {
public:
    virtual ~ISession() = default;

    virtual CommandResult execute(const contracts::Command& command) = 0;
    virtual void advance() = 0;

    virtual contracts::Circuit circuit() const = 0;
    virtual contracts::CircuitNets nets() const = 0;
    virtual SimulationView simulation() const = 0;
    virtual std::optional<std::vector<Sample>> samples(const Signal& signal) const = 0;

    [[nodiscard]] virtual Subscription subscribe(std::function<void(const Event&)> listener) = 0;
};

}
