#include <zener/library/ComponentLibrary.hpp>
#include <zener/session/FileProjectStore.hpp>
#include <zener/session/Session.hpp>
#include <zener/sim/SpiceSimulator.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <cstdint>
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
using zener::contracts::SetWiper;
using zener::contracts::StartSimulation;
using zener::session::NetVoltage;
using zener::session::Session;

constexpr auto patience = 10s;
constexpr double tolerance = 0.01;
constexpr std::size_t potentiometer = 2;
constexpr std::size_t wiperPin = 1;

std::string uuid(int number)
{
    return "5b0c7f0e-3a52-4c55-9a0e-0d5a3f1f6a" + std::to_string(10 + number);
}

Point at(std::int64_t column, std::int64_t row)
{
    return {.x = column * 2540000, .y = row * 2540000};
}

PlaceComponent place(int number, std::string reference, std::string libraryId, Point position)
{
    return {.id = uuid(number),
            .reference = std::move(reference),
            .library_id = std::move(libraryId),
            .position = position};
}

class LiveWiperTests : public ::testing::Test {
protected:
    void SetUp() override
    {
        const std::vector<Command> commands{
            place(1, "V1", "dc_source", at(0, 0)),
            place(2, "GND1", "ground", at(0, 2)),
            place(3, "RV1", "potentiometer", at(4, 0)),
            place(4, "R1", "resistor", at(6, -4)),
            AddWire{.id = uuid(5), .points = {at(0, -2), at(2, -2), at(2, 0)}},
            AddWire{.id = uuid(6), .points = {at(6, 0), at(6, 2), at(0, 2)}},
            AddWire{.id = uuid(7), .points = {at(4, -2), at(4, -4)}},
            AddWire{.id = uuid(8), .points = {at(8, -4), at(8, 2), at(6, 2)}}};
        for (const auto& command : commands) {
            const auto result = session.execute(command);
            ASSERT_TRUE(result.ok()) << result.code << ": " << result.message;
        }
        const auto result = session.execute(
            zener::contracts::SetParameters{.component_id = uuid(4), .parameters = {{"resistance", 1e8}}});
        ASSERT_TRUE(result.ok()) << result.message;
    }

    bool moveTo(double position)
    {
        return session.execute(SetWiper{.component_id = uuid(3), .position = position}).ok();
    }

    double wiperVolts() const
    {
        const auto net = session.nets().componentPins.at(potentiometer).at(wiperPin);
        const auto samples = session.samples(NetVoltage{net});
        return samples && !samples->empty() ? samples->back().value : std::nan("");
    }

    bool awaitVolts(double expected)
    {
        const auto deadline = std::chrono::steady_clock::now() + patience;
        while (std::chrono::steady_clock::now() < deadline) {
            session.advance();
            if (std::abs(wiperVolts() - expected) < expected * tolerance) {
                return true;
            }
            std::this_thread::sleep_for(1ms);
        }
        return false;
    }

    const zener::library::ComponentLibrary library{ZENER_COMPONENTS_DIR};
    zener::sim::SpiceSimulator simulator{ZENER_SPICE_WORKER_PATH};
    zener::session::FileProjectStore store;
    Session session{library, simulator, store};
};

TEST_F(LiveWiperTests, MovementDuringARunChangesTheVoltageWithoutARestart)
{
    ASSERT_TRUE(session.execute(StartSimulation{}).ok());
    ASSERT_TRUE(awaitVolts(2.5)) << wiperVolts();
    const auto worker = simulator.workerPid();

    const bool moved = moveTo(0.25);

    EXPECT_TRUE(moved);
    EXPECT_TRUE(awaitVolts(3.75)) << wiperVolts();
    EXPECT_EQ(simulator.workerPid(), worker);
}

TEST_F(LiveWiperTests, PositionChosenBeforeTheRunIsApplied)
{
    ASSERT_TRUE(moveTo(0.25));

    ASSERT_TRUE(session.execute(StartSimulation{}).ok());

    EXPECT_TRUE(awaitVolts(3.75)) << wiperVolts();
}

}
