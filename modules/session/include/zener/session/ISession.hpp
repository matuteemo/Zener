#pragma once

#include <zener/calc/Spectrum.hpp>
#include <zener/contracts/CircuitNets.hpp>
#include <zener/contracts/Formats.hpp>
#include <zener/contracts/ISimulator.hpp>
#include <zener/instruments/Multimeter.hpp>
#include <zener/instruments/Oscilloscope.hpp>

#include <array>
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

struct Overload {
    std::string componentId{};
    std::string name{};
    std::string quantity{};
    double maximum{};
    double highest{};
    double firstTime{};

    bool operator==(const Overload&) const = default;
};

struct ProjectView {
    std::optional<std::string> path{};
    bool modified{};
    bool canUndo{};
    bool canRedo{};

    bool operator==(const ProjectView&) const = default;
};

enum class Event { CircuitChanged, SimulationStateChanged, SwitchChanged, WiperMoved, InstrumentChanged, SpectrumReady,
                   OverloadsChanged, ProjectChanged };

using ChannelSpectra = std::array<std::optional<calc::Spectrum>, instruments::oscilloscopeChannels>;

using Subscription = std::shared_ptr<void>;

class ISession {
public:
    virtual ~ISession() = default;

    virtual CommandResult execute(const contracts::Command& command) = 0;
    virtual void advance() = 0;

    virtual contracts::Circuit circuit() const = 0;
    virtual contracts::CircuitNets nets() const = 0;
    virtual SimulationView simulation() const = 0;
    virtual std::vector<Overload> overloads() const = 0;
    virtual ProjectView project() const = 0;
    virtual std::optional<std::vector<Sample>> samples(const Signal& signal) const = 0;

    virtual std::optional<contracts::OscilloscopeSettings> oscilloscopeSettings(const std::string& id) const = 0;
    virtual std::optional<instruments::OscilloscopeView> oscilloscopeView(const std::string& id,
                                                                          std::size_t columns) const = 0;
    virtual std::optional<ChannelSpectra> oscilloscopeSpectra(const std::string& id) const = 0;
    virtual std::optional<contracts::MultimeterSettings> multimeterSettings(const std::string& id) const = 0;
    virtual std::optional<instruments::MultimeterReading> multimeterReading(const std::string& id) const = 0;

    [[nodiscard]] virtual Subscription subscribe(std::function<void(const Event&)> listener) = 0;
};

}
