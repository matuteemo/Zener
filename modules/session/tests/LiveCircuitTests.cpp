#include <zener/library/ComponentLibrary.hpp>
#include <zener/session/Session.hpp>
#include <zener/sim/SpiceSimulator.hpp>

#include <gtest/gtest.h>

#include <signal.h>
#include <sys/types.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

namespace {

using namespace std::chrono_literals;

using zener::contracts::PauseSimulation;
using zener::contracts::SetSwitch;
using zener::contracts::SimulationState;
using zener::contracts::StartSimulation;
using zener::contracts::StopSimulation;
using zener::session::Event;
using zener::session::Session;

constexpr auto patience = 10s;
constexpr auto stopLimit = 250ms;
constexpr double ledCurrent = 12.75e-3;
constexpr double litBrightness = 0.64;
constexpr double brightnessTolerance = 0.01;

bool processExists(pid_t process)
{
    return kill(process, 0) == 0 || errno != ESRCH;
}

class LiveCircuitTests : public ::testing::Test {
protected:
    void SetUp() override
    {
        std::ifstream file(ZENER_SAMPLE_PROJECTS_DIR "/switched_led.json");
        ASSERT_TRUE(file.is_open()) << "the sample circuit is missing";
        const std::string text{std::istreambuf_iterator<char>(file), {}};
        for (const auto& command : zener::contracts::readCommands(text)) {
            const auto result = session.execute(command);
            ASSERT_TRUE(result.ok()) << result.code << ": " << result.message;
        }
    }

    std::string idOf(const std::string& libraryId) const
    {
        const auto components = session.circuit().components;
        const auto found = std::ranges::find(components, libraryId, &zener::contracts::Component::library_id);
        return found == components.end() ? std::string{} : found->id;
    }

    bool closeSwitch() { return session.execute(SetSwitch{.component_id = idOf("switch"), .closed = true}).ok(); }

    double brightness() const { return session.simulation().brightness.at(idOf("led")); }

    bool advanceUntil(const std::function<bool()>& done)
    {
        const auto deadline = std::chrono::steady_clock::now() + patience;
        while (std::chrono::steady_clock::now() < deadline) {
            session.advance();
            if (done()) {
                return true;
            }
            std::this_thread::sleep_for(1ms);
        }
        return false;
    }

    bool awaitLight()
    {
        return advanceUntil([&] { return std::abs(brightness() - litBrightness) < brightnessTolerance; });
    }

    void startAndAwaitReadings()
    {
        const auto result = session.execute(StartSimulation{});
        ASSERT_TRUE(result.ok()) << result.code << ": " << result.message;
        ASSERT_TRUE(advanceUntil([&] { return simulator.latestCurrent("VD1_sense").has_value(); }))
            << session.simulation().lastError;
    }

    void signalWorker(int signal)
    {
        const pid_t worker = simulator.workerPid().value_or(0);
        ASSERT_GT(worker, 0);
        ASSERT_EQ(kill(worker, signal), 0);
    }

    const zener::library::ComponentLibrary library{ZENER_COMPONENTS_DIR};
    zener::sim::SpiceSimulator simulator{ZENER_SPICE_WORKER_PATH};
    Session session{library, simulator};
};

TEST_F(LiveCircuitTests, SampleLoadsFiveComponents)
{
    EXPECT_EQ(session.circuit().components.size(), 5U);
    EXPECT_EQ(session.simulation().switchClosed.size(), 1U);
    EXPECT_EQ(session.simulation().brightness.size(), 1U);
}

TEST_F(LiveCircuitTests, ClosingTheSwitchLightsTheLedWithoutARestart)
{
    ASSERT_NO_FATAL_FAILURE(startAndAwaitReadings());
    const double dark = brightness();
    const auto worker = simulator.workerPid();

    ASSERT_TRUE(closeSwitch());

    EXPECT_LT(dark, 0.01);
    EXPECT_TRUE(awaitLight()) << brightness();
    EXPECT_EQ(simulator.workerPid(), worker);
}

TEST_F(LiveCircuitTests, SwitchClosedBeforeTheRunLightsTheLed)
{
    ASSERT_TRUE(closeSwitch());

    ASSERT_TRUE(session.execute(StartSimulation{}).ok());

    EXPECT_TRUE(awaitLight()) << brightness();
}

TEST_F(LiveCircuitTests, LedCurrentOfTheSampleIsTheExpectedOne)
{
    ASSERT_TRUE(closeSwitch());
    ASSERT_NO_FATAL_FAILURE(startAndAwaitReadings());

    ASSERT_TRUE(awaitLight()) << brightness();

    EXPECT_NEAR(simulator.latestCurrent("VD1_sense").value_or(0.0), ledCurrent, ledCurrent * 0.01);
}

TEST_F(LiveCircuitTests, PausedLedStaysLitWithoutSpeed)
{
    ASSERT_TRUE(closeSwitch());
    ASSERT_NO_FATAL_FAILURE(startAndAwaitReadings());
    ASSERT_TRUE(awaitLight()) << brightness();

    ASSERT_TRUE(session.execute(PauseSimulation{}).ok());
    session.advance();

    EXPECT_EQ(session.simulation().state, SimulationState::Paused);
    EXPECT_DOUBLE_EQ(session.simulation().percentRealTime, 0.0);
    EXPECT_NEAR(brightness(), litBrightness, brightnessTolerance);
}

TEST_F(LiveCircuitTests, KilledWorkerFailsWithOneEventAndCanStartAgain)
{
    ASSERT_NO_FATAL_FAILURE(startAndAwaitReadings());
    std::vector<Event> events;
    const auto subscription = session.subscribe([&](const Event& event) { events.push_back(event); });

    ASSERT_NO_FATAL_FAILURE(signalWorker(SIGKILL));

    EXPECT_TRUE(advanceUntil([&] { return session.simulation().state == SimulationState::Failed; }));
    EXPECT_FALSE(session.simulation().lastError.empty());
    EXPECT_EQ(events, std::vector{Event::SimulationStateChanged});
    EXPECT_NO_FATAL_FAILURE(startAndAwaitReadings());
}

TEST_F(LiveCircuitTests, StopEndsASuspendedWorkerInTime)
{
    ASSERT_NO_FATAL_FAILURE(startAndAwaitReadings());
    const pid_t worker = simulator.workerPid().value_or(0);
    ASSERT_NO_FATAL_FAILURE(signalWorker(SIGSTOP));

    const auto begin = std::chrono::steady_clock::now();
    const auto result = session.execute(StopSimulation{});
    const auto elapsed = std::chrono::steady_clock::now() - begin;

    EXPECT_TRUE(result.ok()) << result.message;
    EXPECT_LT(elapsed, stopLimit);
    EXPECT_EQ(session.simulation().state, SimulationState::Stopped);
    EXPECT_FALSE(processExists(worker));
}

}
