#include <zener/library/ComponentLibrary.hpp>
#include <zener/session/FileProjectStore.hpp>
#include <zener/session/Session.hpp>
#include <zener/sim/SpiceSimulator.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {

using namespace std::chrono_literals;

using zener::contracts::AddWire;
using zener::contracts::Command;
using zener::contracts::PlaceComponent;
using zener::contracts::Point;
using zener::contracts::SetParameters;
using zener::contracts::SimulationState;
using zener::contracts::StartSimulation;
using zener::contracts::StopSimulation;
using zener::session::NetVoltage;
using zener::session::Overload;
using zener::session::Session;

using Overloaded = std::set<std::pair<std::string, std::string>>;

constexpr std::int64_t componentSpacing = 40;
constexpr std::int64_t firstBusRow = 20;

struct Part {
    std::string reference;
    std::string libraryId;
    std::vector<std::int64_t> nodes;
    std::map<std::string, double> parameters{};
};

Point at(std::int64_t column, std::int64_t row)
{
    return {.x = column * 2540000, .y = row * 2540000};
}

class LiveOverloadTests : public ::testing::Test {
protected:
    void build(const std::vector<Part>& parts)
    {
        std::int64_t column = 0;
        std::int64_t lastNode = 0;
        for (const auto& part : parts) {
            ids[part.reference] = nextId();
            execute(PlaceComponent{.id = ids[part.reference],
                                   .reference = part.reference,
                                   .library_id = part.libraryId,
                                   .position = at(column, 0),
                                   .parameters = part.parameters});
            for (std::size_t pin = 0; pin < part.nodes.size(); ++pin) {
                connect(session.circuit().components.back().pins.at(pin).position, column, pin, part.nodes[pin]);
                lastNode = std::max(lastNode, part.nodes[pin]);
            }
            column += componentSpacing;
        }
        for (std::int64_t node = 0; node <= lastNode; ++node) {
            const auto row = firstBusRow + node;
            execute(AddWire{.id = nextId(), .points = {at(-componentSpacing, row), at(column, row)}});
        }
        execute(PlaceComponent{
            .id = nextId(), .reference = "GND1", .library_id = "ground", .position = at(column, firstBusRow)});
    }

    void runFor(double seconds)
    {
        execute(StartSimulation{});
        const auto deadline = std::chrono::steady_clock::now() + 30s;
        while (simulatedTime() < seconds && std::chrono::steady_clock::now() < deadline) {
            session.advance();
            std::this_thread::sleep_for(5ms);
        }
        ASSERT_GE(simulatedTime(), seconds) << session.simulation().lastError;
    }

    void execute(const Command& command)
    {
        const auto result = session.execute(command);
        EXPECT_TRUE(result.ok()) << result.code << ": " << result.message;
    }

    Overloaded overloaded() const
    {
        Overloaded found;
        for (const auto& overload : session.overloads()) {
            const auto part = std::ranges::find_if(
                ids, [&](const auto& placed) { return placed.second == overload.componentId; });
            found.emplace(part == ids.end() ? overload.componentId : part->first, overload.name);
        }
        return found;
    }

    const zener::library::ComponentLibrary library{ZENER_COMPONENTS_DIR};
    zener::sim::SpiceSimulator simulator{ZENER_SPICE_WORKER_PATH};
    zener::session::FileProjectStore store;
    Session session{library, simulator, store};
    std::map<std::string, std::string> ids;

private:
    std::string nextId() { return "5b0c7f0e-3a52-4c55-9a0e-0d5a3f1f6" + std::to_string(++lastId); }

    void connect(Point pin, std::int64_t center, std::size_t index, std::int64_t node)
    {
        const bool isLeft = pin.x < at(center, 0).x;
        const auto distance = 4 + static_cast<std::int64_t>(index);
        const auto column = isLeft ? center - distance : center + distance;
        const Point corner{.x = at(column, 0).x, .y = pin.y};
        execute(AddWire{.id = nextId(), .points = {pin, corner, at(column, firstBusRow + node)}});
    }

    double simulatedTime() const
    {
        const auto samples = session.samples(NetVoltage{session.nets().componentPins.front().front()});
        return samples && !samples->empty() ? samples->back().time : 0.0;
    }

    int lastId{100};
};

TEST_F(LiveOverloadTests, OverloadedResistorIsReturnedWhileTheRunContinues)
{
    ASSERT_NO_FATAL_FAILURE(build({{"V1", "dc_source", {1, 0}},
                                   {"R1", "resistor", {1, 0}, {{"resistance", 100.0}, {"power_rating", 0.125}}}}));

    ASSERT_NO_FATAL_FAILURE(runFor(5.0));

    ASSERT_EQ(overloaded(), (Overloaded{{"R1", "power"}}));
    EXPECT_GT(session.overloads().front().highest, 0.24);
    EXPECT_LT(session.overloads().front().highest, 0.26);
    EXPECT_EQ(session.simulation().state, SimulationState::Running);
}

TEST_F(LiveOverloadTests, PeakOfACoilIsStillReturnedAfterOneSecond)
{
    ASSERT_NO_FATAL_FAILURE(build(
        {{"V1", "dc_source", {1, 0}, {{"voltage", 12.0}}},
         {"L1", "inductor", {1, 2}, {{"inductance", 0.1}, {"series_resistance", 100.0}}},
         {"V2", "pulse_source", {3, 0}, {{"high_voltage", 10.0}, {"high_time", 0.02}, {"low_time", 1.0}}},
         {"M1", "nmos", {2, 3, 0}}}));

    ASSERT_NO_FATAL_FAILURE(runFor(1.0));

    ASSERT_EQ(overloaded(), (Overloaded{{"M1", "drain_source_voltage"}}));
    EXPECT_GT(session.overloads().front().highest, 65.0);
    EXPECT_LT(session.overloads().front().firstTime, 0.05);
}

TEST_F(LiveOverloadTests, AstableOverloadsItsBasesAtNineVoltsButNotAtFive)
{
    ASSERT_NO_FATAL_FAILURE(build({{"V1", "dc_source", {1, 0}, {{"voltage", 5.0}}},
                                   {"R1", "resistor", {1, 2}, {{"resistance", 470.0}}},
                                   {"R2", "resistor", {1, 3}, {{"resistance", 47e3}}},
                                   {"R3", "resistor", {1, 4}, {{"resistance", 47e3}}},
                                   {"R4", "resistor", {1, 5}, {{"resistance", 470.0}}},
                                   {"C1", "capacitor", {2, 4}, {{"capacitance", 1e-5}}},
                                   {"C2", "capacitor", {5, 3}, {{"capacitance", 1e-5}}},
                                   {"Q1", "npn", {2, 3, 0}},
                                   {"Q2", "npn", {5, 4, 0}}}));

    ASSERT_NO_FATAL_FAILURE(runFor(2.0));
    const auto atFiveVolts = overloaded();
    execute(StopSimulation{});
    execute(SetParameters{.component_id = ids.at("V1"), .parameters = {{"voltage", 9.0}}});
    ASSERT_NO_FATAL_FAILURE(runFor(2.0));

    EXPECT_EQ(atFiveVolts, Overloaded{});
    EXPECT_EQ(overloaded(), (Overloaded{{"Q1", "emitter_base_voltage"}, {"Q2", "emitter_base_voltage"}}));
}

}
