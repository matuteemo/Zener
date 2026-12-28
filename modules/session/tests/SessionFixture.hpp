#pragma once

#include <zener/contracts/IComponentResolver.hpp>
#include <zener/contracts/ISimulator.hpp>
#include <zener/contracts/TextComparison.hpp>
#include <zener/session/FileProjectStore.hpp>
#include <zener/session/Session.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace zener::session::samples {

using contracts::SimulationState;

inline constexpr int source = 1;
inline constexpr int ground = 2;
inline constexpr int switchNumber = 3;
inline constexpr int resistor = 4;
inline constexpr int led = 5;
inline constexpr int returnWire = 6;
inline constexpr int added = 7;
inline constexpr int absent = 9;

inline constexpr double ledCurrent = 12.75e-3;

inline std::string uuid(int number)
{
    return "5b0c7f0e-3a52-4c55-9a0e-0d5a3f1f6a" + std::to_string(10 + number);
}

inline std::string upperCaseUuid(int number)
{
    return "5B0C7F0E-3A52-4C55-9A0E-0D5A3F1F6A" + std::to_string(10 + number);
}

inline constexpr contracts::Point at(std::int64_t column, std::int64_t row)
{
    return {.x = column * 2540000, .y = row * 2540000};
}

inline contracts::PlaceComponent place(int number, std::string reference, std::string libraryId,
                                       contracts::Point position, std::map<std::string, double> parameters = {})
{
    return {.id = uuid(number),
            .reference = std::move(reference),
            .library_id = std::move(libraryId),
            .position = position,
            .rotation = 0,
            .parameters = std::move(parameters)};
}

inline std::vector<contracts::Command> sampleCommands()
{
    return {place(source, "V1", "dc_source", at(0, 0)),
            place(ground, "GND1", "ground", at(0, 2)),
            place(switchNumber, "S1", "switch", at(2, -2)),
            place(resistor, "R1", "resistor", at(6, -2), {{"resistance", 220.0}}),
            place(led, "D1", "led", at(10, -2)),
            contracts::AddWire{.id = uuid(returnWire), .points = {at(12, -2), at(12, 2), at(0, 2)}}};
}

inline contracts::SetSwitch setSwitch(bool closed)
{
    return {.component_id = uuid(switchNumber), .closed = closed};
}

class FakeResolver final : public contracts::IComponentResolver {
public:
    std::optional<contracts::ComponentDescriptor> resolve(std::string_view libraryId) const override
    {
        const auto found = descriptors.find(libraryId);
        return found == descriptors.end() ? std::nullopt : std::optional{found->second};
    }

private:
    static std::vector<contracts::Pin> horizontalPins(std::string left, std::string right)
    {
        return {{.name = std::move(left), .position = at(-2, 0)}, {.name = std::move(right), .position = at(2, 0)}};
    }

    const std::map<std::string, contracts::ComponentDescriptor, std::less<>> descriptors{
        {"dc_source",
         {.id = "dc_source",
          .pins = {{.name = "positive", .position = at(0, -2)}, {.name = "negative", .position = at(0, 2)}},
          .parameters = {{"voltage", 5.0}},
          .model = {"V{ref} {pin.positive} {pin.negative} {param.voltage}"},
          .current = "V{ref}"}},
        {"ground", {.id = "ground", .pins = {{.name = "gnd", .position = {}}}}},
        {"switch",
         {.id = "switch",
          .pins = horizontalPins("1", "2"),
          .model = {"V{ref}_control {ref}_control 0 dc 0 external", "B{ref} {pin.1} {pin.2} I=V({ref}_control)"},
          .control = "V{ref}_control",
          .current = "V{ref}_sense"}},
        {"resistor",
         {.id = "resistor",
          .pins = horizontalPins("1", "2"),
          .parameters = {{"resistance", 1000.0}},
          .positive = {{"resistance"}},
          .model = {"R{ref} {pin.1} {pin.2} {param.resistance}"},
          .current = "V{ref}_sense"}},
        {"rated_resistor",
         {.id = "rated_resistor",
          .pins = horizontalPins("1", "2"),
          .parameters = {{"resistance", 1000.0}},
          .model = {"R{ref} {pin.1} {pin.2} {param.resistance}"},
          .limits = {{{.name = "power", .quantity = "power", .vector = "@r{ref}[p]", .maximum = 0.25}}}}},
        {"led",
         {.id = "led",
          .pins = horizontalPins("anode", "cathode"),
          .parameters = {{"nominal_current", 0.02}},
          .positive = {{"nominal_current"}},
          .model = {"V{ref}_sense {pin.anode} {pin.cathode} 0"},
          .current = "V{ref}_sense",
          .light = {{.source = "V{ref}_sense", .nominal_current = 0.02}}}},
        {"potentiometer",
         {.id = "potentiometer",
          .pins = {{.name = "1", .position = at(-2, 0)},
                   {.name = "wiper", .position = at(0, -2)},
                   {.name = "2", .position = at(2, 0)}},
          .model = {"V{ref}_control {ref}_control 0 dc 0 external"},
          .wiper = "V{ref}_control"}},
        {"oscilloscope",
         {.id = "oscilloscope",
          .pins = {{.name = "channel_1", .position = at(-3, -1)},
                   {.name = "channel_2", .position = at(-3, 1)},
                   {.name = "reference", .position = at(0, 3)}},
          .parameters = {{"input_resistance", 1e7}},
          .model = {"E{ref}_1 {ref}_1 0 {pin.channel_1} {pin.reference} 1",
                    "E{ref}_2 {ref}_2 0 {pin.channel_2} {pin.reference} 1"},
          .open_pins = {{"channel_1", "channel_2"}},
          .grounded_pins = {{"reference"}},
          .instrument = {{.kind = "oscilloscope", .voltages = {"{ref}_1", "{ref}_2"}, .currents = {}}}}},
        {"multimeter",
         {.id = "multimeter",
          .pins = {{.name = "ampere", .position = at(-2, 3)},
                   {.name = "common", .position = at(0, 3)},
                   {.name = "volt_ohm", .position = at(2, 3)}},
          .parameters = {{"input_resistance", 1e7}},
          .model = {"E{ref}_v {ref}_v 0 {pin.volt_ohm} {pin.common} 1"},
          .open_pins = {{"ampere", "volt_ohm"}},
          .grounded_pins = {{"common"}},
          .instrument = {{.kind = "multimeter",
                          .voltages = {"{ref}_v"},
                          .currents = {"V{ref}_shunt", "V{ref}_test"},
                          .test_source = "V{ref}_control"}}}}};
};

class FakeSimulator final : public contracts::ISimulator {
public:
    void setLimits(const std::vector<contracts::WatchedLimit>& watched) override { limits = watched; }

    void start(const std::vector<std::string>& netlist) override
    {
        if (isMissing) {
            throw std::system_error(std::make_error_code(std::errc::no_such_file_or_directory), "cannot launch");
        }
        netlists.push_back(netlist);
        inputs.clear();
        currents.clear();
        valueSamples.clear();
        currentSamples.clear();
        error.clear();
        current = SimulationState::Running;
    }

    void pause() override { changeTo(SimulationState::Paused); }
    void resume() override { changeTo(SimulationState::Running); }

    void stop() override
    {
        currents.clear();
        valueSamples.clear();
        currentSamples.clear();
        error.clear();
        current = SimulationState::Stopped;
    }

    void setInput(std::string_view name, double value) override
    {
        if (current == SimulationState::Running || current == SimulationState::Paused) {
            inputs[std::string(name)] = value;
        }
    }

    void setFullSignals(const std::vector<contracts::FullSignal>& signals) override { fullSignals = signals; }
    void advance() override { changeTo(current); }
    std::vector<contracts::LimitExcess> takeExcesses() override { return std::exchange(overloads, {}); }
    contracts::FullStream takeFullStream() override { return std::exchange(stream, {}); }

    SimulationState state() const override { return current; }
    double percentRealTime() const override { return current == SimulationState::Running ? 100.0 : 0.0; }
    std::string lastError() const override { return error; }
    std::optional<double> latestValue(std::string_view) const override { return std::nullopt; }

    std::optional<double> latestCurrent(std::string_view name) const override
    {
        const auto found = currents.find(name);
        return found == currents.end() ? std::nullopt : std::optional{found->second};
    }

    std::vector<contracts::Sample> recentValues(std::string_view channel) const override
    {
        return lookupHistory(valueSamples, channel);
    }

    std::vector<contracts::Sample> recentCurrents(std::string_view branch) const override
    {
        return lookupHistory(currentSamples, branch);
    }

    std::vector<contracts::FullSignal> fullSignals{};
    contracts::FullStream stream{};
    std::vector<contracts::WatchedLimit> limits{};
    std::vector<contracts::LimitExcess> overloads{};
    bool isMissing{false};
    std::optional<SimulationState> outcomeOfNextCall{};
    std::vector<std::vector<std::string>> netlists{};
    std::map<std::string, double, std::less<>> inputs{};
    std::map<std::string, double, std::less<>> currents{};
    std::map<std::string, std::vector<contracts::Sample>, std::less<>> valueSamples{};
    std::map<std::string, std::vector<contracts::Sample>, std::less<>> currentSamples{};

private:
    static std::vector<contracts::Sample> lookupHistory(
        const std::map<std::string, std::vector<contracts::Sample>, std::less<>>& history, std::string_view name)
    {
        for (const auto& [key, series] : history) {
            if (contracts::equalIgnoringCase(key, name)) {
                return series;
            }
        }
        return {};
    }

    void changeTo(SimulationState requested)
    {
        current = std::exchange(outcomeOfNextCall, std::nullopt).value_or(requested);
        if (current == SimulationState::Failed) {
            error = "the worker was killed";
        }
    }

    SimulationState current{SimulationState::Stopped};
    std::string error{};
};

class SessionTests : public ::testing::Test {
protected:
    void SetUp() override
    {
        for (const auto& command : sampleCommands()) {
            const auto result = session->execute(command);
            ASSERT_TRUE(result.ok()) << result.code << ": " << result.message;
        }
    }

    bool accepts(const contracts::Command& command) { return session->execute(command).ok(); }

    void advanceTo(SimulationState outcome)
    {
        simulator.outcomeOfNextCall = outcome;
        session->advance();
    }

    void reach(SimulationState state)
    {
        if (state != SimulationState::Stopped) {
            session->execute(contracts::StartSimulation{});
        }
        if (state == SimulationState::Paused) {
            session->execute(contracts::PauseSimulation{});
        }
        if (state == SimulationState::Failed) {
            advanceTo(SimulationState::Failed);
        }
        ASSERT_EQ(session->simulation().state, state);
    }

    Subscription record(std::vector<Event>& events)
    {
        return session->subscribe([&events](const Event& event) { events.push_back(event); });
    }

    const FakeResolver resolver;
    FakeSimulator simulator;
    FileProjectStore store;
    std::unique_ptr<Session> session{std::make_unique<Session>(resolver, simulator, store)};
};

}
