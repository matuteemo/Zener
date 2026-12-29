#include <zener/instruments/Settings.hpp>
#include <zener/library/ComponentLibrary.hpp>
#include <zener/session/FileProjectStore.hpp>
#include <zener/session/Session.hpp>
#include <zener/sim/SpiceSimulator.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {

using namespace std::chrono_literals;

using zener::contracts::AddWire;
using zener::contracts::Command;
using zener::contracts::ComponentPin;
using zener::contracts::ConfigureMultimeter;
using zener::contracts::MoveProbe;
using zener::contracts::PlaceComponent;
using zener::contracts::PlaceProbe;
using zener::contracts::Point;
using zener::contracts::StartSimulation;
using zener::session::Session;

constexpr auto patience = 10s;
constexpr int load = 5;
constexpr int multimeter = 6;
constexpr int voltageProbe = 11;
constexpr int currentProbe = 12;

std::string uuid(int number)
{
    return "5b0c7f0e-3a52-4c55-9a0e-0d5a3f1f6a" + std::to_string(10 + number);
}

constexpr Point at(std::int64_t column, std::int64_t row)
{
    return {.x = column * 2540000, .y = row * 2540000};
}

PlaceComponent place(int number, std::string reference, std::string libraryId, Point position,
                     std::map<std::string, double> parameters = {})
{
    return {.id = uuid(number),
            .reference = std::move(reference),
            .library_id = std::move(libraryId),
            .position = position,
            .parameters = std::move(parameters)};
}

class LiveProbeTests : public ::testing::Test {
protected:
    void SetUp() override
    {
        const std::vector<Command> commands{
            place(1, "V1", "dc_source", at(0, 0), {{"voltage", 10.0}}),
            place(2, "GND1", "ground", at(0, 2)),
            place(3, "R1", "resistor", at(6, -2), {{"resistance", 1e6}}),
            place(4, "R2", "resistor", at(10, -2), {{"resistance", 1e6}}),
            place(load, "R3", "resistor", at(6, -6), {{"resistance", 2e3}}),
            place(multimeter, "XMM1", "multimeter", at(30, 10)),
            AddWire{.id = uuid(7), .points = {at(0, -2), at(4, -2)}},
            AddWire{.id = uuid(8), .points = {at(4, -2), at(4, -6)}},
            AddWire{.id = uuid(9), .points = {at(12, -2), at(12, 2), at(0, 2)}},
            AddWire{.id = uuid(10), .points = {at(8, -6), at(14, -6), at(14, 2), at(12, 2)}},
            PlaceProbe{.id = uuid(voltageProbe), .reference = "TP1", .position = at(8, -2)},
            PlaceProbe{.id = uuid(currentProbe),
                       .reference = "TP2",
                       .target = ComponentPin{.component_id = uuid(load), .pin = "1"}}};
        for (const auto& command : commands) {
            const auto result = session.execute(command);
            ASSERT_TRUE(result.ok()) << result.code << ": " << result.message;
        }
    }

    bool measure(const std::string& function, int probe)
    {
        auto settings = zener::instruments::defaultMultimeter();
        settings.function = function;
        settings.probe_id = uuid(probe);
        return session.execute(ConfigureMultimeter{.component_id = uuid(multimeter), .settings = settings}).ok();
    }

    bool awaitReading(double expected)
    {
        const auto deadline = std::chrono::steady_clock::now() + patience;
        while (std::chrono::steady_clock::now() < deadline) {
            session.advance();
            const auto reading = session.multimeterReading(uuid(multimeter));
            if (reading && reading->direct && std::abs(*reading->direct - expected) < std::abs(expected) * 0.01) {
                return true;
            }
            std::this_thread::sleep_for(5ms);
        }
        return false;
    }

    const zener::library::ComponentLibrary library{ZENER_COMPONENTS_DIR};
    zener::sim::SpiceSimulator simulator{ZENER_SPICE_WORKER_PATH};
    zener::session::FileProjectStore store;
    Session session{library, simulator, store};
};

TEST_F(LiveProbeTests, VoltageProbeDoesNotLoadADividerOfHighResistance)
{
    ASSERT_TRUE(measure("voltage", voltageProbe));

    ASSERT_TRUE(session.execute(StartSimulation{}).ok());

    EXPECT_TRUE(awaitReading(5.0));
}

TEST_F(LiveProbeTests, CurrentProbeChangesItsSignOnTheOtherPin)
{
    ASSERT_TRUE(measure("current", currentProbe));
    ASSERT_TRUE(session.execute(StartSimulation{}).ok());
    ASSERT_TRUE(awaitReading(5e-3));

    ASSERT_TRUE(session.execute(MoveProbe{.probe_id = uuid(currentProbe),
                                          .target = ComponentPin{.component_id = uuid(load), .pin = "2"}}).ok());

    EXPECT_TRUE(awaitReading(-5e-3));
}

TEST_F(LiveProbeTests, ProbeMovedDuringTheRunReadsItsNewNetWithoutRestarting)
{
    ASSERT_TRUE(measure("voltage", voltageProbe));
    ASSERT_TRUE(session.execute(StartSimulation{}).ok());
    ASSERT_TRUE(awaitReading(5.0));
    const auto worker = simulator.workerPid();

    ASSERT_TRUE(session.execute(MoveProbe{.probe_id = uuid(voltageProbe), .position = at(2, -2)}).ok());

    EXPECT_TRUE(awaitReading(10.0));
    EXPECT_EQ(simulator.workerPid(), worker);
}

}
