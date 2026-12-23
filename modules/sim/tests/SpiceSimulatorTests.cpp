#include <zener/sim/SpiceSimulator.hpp>

#include <gtest/gtest.h>

#include <signal.h>
#include <sys/types.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

namespace {

namespace fs = std::filesystem;

using namespace std::chrono_literals;

using zener::contracts::SimulationState;
using zener::sim::SpiceSimulator;

constexpr auto patience = 10s;
constexpr auto stopLimit = 250ms;

std::vector<std::string> dividerNetlist(const std::string& stopTime)
{
    return {"Divider",     "VIN in 0 dc 0 external",      "R1 in out 1k",
            "R2 out 0 1k", ".tran 20u " + stopTime + " 0 20u", ".end"};
}

std::vector<std::string> endlessNetlist()
{
    return dividerNetlist("1e6");
}

bool advanceUntil(SpiceSimulator& simulator, const std::function<bool()>& done)
{
    const auto deadline = std::chrono::steady_clock::now() + patience;
    while (std::chrono::steady_clock::now() < deadline) {
        simulator.advance();
        if (done()) {
            return true;
        }
        std::this_thread::sleep_for(1ms);
    }
    return false;
}

bool awaitState(SpiceSimulator& simulator, SimulationState state)
{
    return advanceUntil(simulator, [&] { return simulator.state() == state; });
}

bool awaitOutput(SpiceSimulator& simulator, double volts)
{
    return advanceUntil(simulator, [&] {
        const auto output = simulator.latestValue("out");
        return output && std::abs(*output - volts) < 1e-6;
    });
}

bool startAndAwaitOutput(SpiceSimulator& simulator)
{
    simulator.start(endlessNetlist());
    return awaitOutput(simulator, 0.0);
}

bool signalWorker(const SpiceSimulator& simulator, int signal)
{
    const auto worker = simulator.workerPid();
    return worker && *worker > 0 && kill(*worker, signal) == 0;
}

bool failByKillingTheWorker(SpiceSimulator& simulator)
{
    return startAndAwaitOutput(simulator) && signalWorker(simulator, SIGKILL)
        && awaitState(simulator, SimulationState::Failed);
}

bool processExists(pid_t process)
{
    return kill(process, 0) == 0 || errno != ESRCH;
}

class WorkerLink {
public:
    WorkerLink() : path(fs::path(testing::TempDir()) / ("zener-worker-link-" + std::to_string(getpid())))
    {
        fs::create_symlink(ZENER_SPICE_WORKER_PATH, path);
    }

    WorkerLink(const WorkerLink&) = delete;
    WorkerLink& operator=(const WorkerLink&) = delete;

    ~WorkerLink() { remove(); }

    const fs::path& location() const { return path; }

    void remove() const
    {
        std::error_code ignored;
        fs::remove(path, ignored);
    }

private:
    fs::path path;
};

TEST(SpiceSimulatorTests, FullCycleReportsEachState)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    std::vector<SimulationState> states{simulator.state()};

    simulator.start(endlessNetlist());
    states.push_back(simulator.state());
    simulator.pause();
    states.push_back(simulator.state());
    simulator.resume();
    states.push_back(simulator.state());
    simulator.stop();
    states.push_back(simulator.state());

    const std::vector<SimulationState> expected{SimulationState::Stopped, SimulationState::Running,
                                                SimulationState::Paused, SimulationState::Running,
                                                SimulationState::Stopped};
    EXPECT_EQ(states, expected);
}

TEST(SpiceSimulatorTests, PauseIsVisibleBeforeAdvancing)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    simulator.start(endlessNetlist());
    ASSERT_TRUE(advanceUntil(simulator, [&] { return simulator.percentRealTime() > 0.0; })) << simulator.lastError();

    simulator.pause();

    EXPECT_EQ(simulator.state(), SimulationState::Paused);
    EXPECT_DOUBLE_EQ(simulator.percentRealTime(), 0.0);
}

TEST(SpiceSimulatorTests, PauseHoldsWhileAdvancing)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    ASSERT_TRUE(startAndAwaitOutput(simulator)) << simulator.lastError();
    simulator.pause();

    simulator.advance();

    EXPECT_EQ(simulator.state(), SimulationState::Paused);
    EXPECT_DOUBLE_EQ(simulator.percentRealTime(), 0.0);
    EXPECT_TRUE(simulator.latestValue("out").has_value());
}

TEST(SpiceSimulatorTests, ResumeContinuesTheRun)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    ASSERT_TRUE(startAndAwaitOutput(simulator)) << simulator.lastError();
    simulator.pause();
    simulator.setInput("VIN", 5.0);

    simulator.resume();

    EXPECT_TRUE(awaitOutput(simulator, 2.5)) << simulator.lastError();
    EXPECT_EQ(simulator.state(), SimulationState::Running);
}

TEST(SpiceSimulatorTests, InputChangeReachesTheLatestValue)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    ASSERT_TRUE(startAndAwaitOutput(simulator)) << simulator.lastError();

    simulator.setInput("VIN", 5.0);

    EXPECT_TRUE(awaitOutput(simulator, 2.5)) << simulator.lastError();
}

TEST(SpiceSimulatorTests, InputSetRightAfterStartIsApplied)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    simulator.start(endlessNetlist());

    simulator.setInput("VIN", 5.0);

    EXPECT_TRUE(awaitOutput(simulator, 2.5)) << simulator.lastError();
}

TEST(SpiceSimulatorTests, LatestValueIgnoresLetterCase)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    ASSERT_TRUE(startAndAwaitOutput(simulator)) << simulator.lastError();
    simulator.setInput("VIN", 5.0);
    ASSERT_TRUE(awaitOutput(simulator, 2.5)) << simulator.lastError();

    const std::optional<double> output = simulator.latestValue("OUT");

    ASSERT_TRUE(output.has_value());
    EXPECT_NEAR(*output, 2.5, 1e-6);
}

TEST(SpiceSimulatorTests, LatestCurrentFindsTheSourceInAnyLetterCase)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    ASSERT_TRUE(startAndAwaitOutput(simulator)) << simulator.lastError();
    simulator.setInput("VIN", 5.0);
    ASSERT_TRUE(awaitOutput(simulator, 2.5)) << simulator.lastError();

    const std::optional<double> upperCase = simulator.latestCurrent("VIN");
    const std::optional<double> lowerCase = simulator.latestCurrent("vin");

    ASSERT_TRUE(upperCase.has_value());
    ASSERT_TRUE(lowerCase.has_value());
    EXPECT_NEAR(*upperCase, -0.0025, 1e-8);
    EXPECT_NEAR(*lowerCase, -0.0025, 1e-8);
}

TEST(SpiceSimulatorTests, UnknownNamesHaveNoValue)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    ASSERT_TRUE(startAndAwaitOutput(simulator)) << simulator.lastError();

    EXPECT_FALSE(simulator.latestValue("missing").has_value());
    EXPECT_FALSE(simulator.latestCurrent("out").has_value());
}

TEST(SpiceSimulatorTests, KilledWorkerFailsWithAnError)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    ASSERT_TRUE(startAndAwaitOutput(simulator)) << simulator.lastError();

    ASSERT_TRUE(signalWorker(simulator, SIGKILL));

    EXPECT_TRUE(awaitState(simulator, SimulationState::Failed));
    EXPECT_FALSE(simulator.lastError().empty());
    EXPECT_DOUBLE_EQ(simulator.percentRealTime(), 0.0);
}

TEST(SpiceSimulatorTests, CommandsDoNotHideAFailure)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    ASSERT_TRUE(failByKillingTheWorker(simulator));

    simulator.pause();
    const SimulationState afterPause = simulator.state();
    simulator.resume();
    const SimulationState afterResume = simulator.state();

    EXPECT_EQ(afterPause, SimulationState::Failed);
    EXPECT_EQ(afterResume, SimulationState::Failed);
}

TEST(SpiceSimulatorTests, StartAfterAFailureRunsAndClearsTheError)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    ASSERT_TRUE(failByKillingTheWorker(simulator));

    simulator.start(endlessNetlist());

    EXPECT_TRUE(simulator.lastError().empty()) << simulator.lastError();
    EXPECT_TRUE(awaitOutput(simulator, 0.0)) << simulator.lastError();
    EXPECT_EQ(simulator.state(), SimulationState::Running);
}

TEST(SpiceSimulatorTests, StartForgetsTheValuesOfThePreviousRun)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    ASSERT_TRUE(startAndAwaitOutput(simulator)) << simulator.lastError();
    simulator.stop();

    simulator.start(endlessNetlist());

    EXPECT_FALSE(simulator.latestValue("out").has_value());
    EXPECT_TRUE(awaitOutput(simulator, 0.0)) << simulator.lastError();
}

TEST(SpiceSimulatorTests, StopAfterAFailureClearsTheError)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    ASSERT_TRUE(failByKillingTheWorker(simulator));

    simulator.stop();

    EXPECT_EQ(simulator.state(), SimulationState::Stopped);
    EXPECT_TRUE(simulator.lastError().empty()) << simulator.lastError();
}

TEST(SpiceSimulatorTests, StopEndsASuspendedWorkerInTime)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    ASSERT_TRUE(startAndAwaitOutput(simulator)) << simulator.lastError();
    const pid_t worker = simulator.workerPid().value_or(0);
    ASSERT_TRUE(signalWorker(simulator, SIGSTOP));

    const auto begin = std::chrono::steady_clock::now();
    simulator.stop();
    const auto elapsed = std::chrono::steady_clock::now() - begin;

    EXPECT_LT(elapsed, stopLimit);
    EXPECT_EQ(simulator.state(), SimulationState::Stopped);
    EXPECT_TRUE(simulator.lastError().empty()) << simulator.lastError();
    EXPECT_FALSE(processExists(worker));
}

TEST(SpiceSimulatorTests, DestructionEndsASuspendedWorkerInTime)
{
    auto simulator = std::make_unique<SpiceSimulator>(ZENER_SPICE_WORKER_PATH);
    ASSERT_TRUE(startAndAwaitOutput(*simulator)) << simulator->lastError();
    const pid_t worker = simulator->workerPid().value_or(0);
    ASSERT_TRUE(signalWorker(*simulator, SIGSTOP));

    const auto begin = std::chrono::steady_clock::now();
    simulator.reset();
    const auto elapsed = std::chrono::steady_clock::now() - begin;

    EXPECT_LT(elapsed, stopLimit);
    EXPECT_FALSE(processExists(worker));
}

TEST(SpiceSimulatorTests, DestructionEndsAHealthyWorkerWithoutErrors)
{
    testing::internal::CaptureStderr();
    auto simulator = std::make_unique<SpiceSimulator>(ZENER_SPICE_WORKER_PATH);
    const bool running = startAndAwaitOutput(*simulator);
    const pid_t worker = simulator->workerPid().value_or(0);

    simulator.reset();
    const std::string errors = testing::internal::GetCapturedStderr();

    EXPECT_TRUE(running);
    EXPECT_EQ(errors, "");
    EXPECT_GT(worker, 0);
    EXPECT_FALSE(processExists(worker));
}

TEST(SpiceSimulatorTests, CommandsAfterStopKeepItStopped)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    ASSERT_TRUE(startAndAwaitOutput(simulator)) << simulator.lastError();
    simulator.stop();

    simulator.pause();
    simulator.resume();
    simulator.setInput("VIN", 5.0);
    simulator.advance();

    EXPECT_EQ(simulator.state(), SimulationState::Stopped);
    EXPECT_FALSE(simulator.workerPid().has_value());
}

TEST(SpiceSimulatorTests, FinishedRunIsStoppedAndCanStartAgain)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    simulator.start(dividerNetlist("10m"));
    ASSERT_EQ(simulator.state(), SimulationState::Running);

    const bool finished = awaitState(simulator, SimulationState::Stopped);
    simulator.start(endlessNetlist());

    EXPECT_TRUE(finished) << simulator.lastError();
    EXPECT_EQ(simulator.state(), SimulationState::Running);
}

TEST(SpiceSimulatorTests, MissingWorkerThrowsAndKeepsTheState)
{
    const WorkerLink link;
    SpiceSimulator simulator(link.location());
    ASSERT_TRUE(failByKillingTheWorker(simulator));
    const std::string error = simulator.lastError();
    link.remove();

    EXPECT_THROW(simulator.start(endlessNetlist()), std::system_error);

    EXPECT_EQ(simulator.state(), SimulationState::Failed);
    EXPECT_EQ(simulator.lastError(), error);
}

TEST(SpiceSimulatorTests, RecentValuesFollowInputChangesInOrder)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    const bool started = startAndAwaitOutput(simulator);
    simulator.setInput("VIN", 5.0);
    const bool settled = awaitOutput(simulator, 2.5);

    const auto voltages = simulator.recentValues("OUT");

    EXPECT_TRUE(started) << simulator.lastError();
    EXPECT_TRUE(settled) << simulator.lastError();
    ASSERT_FALSE(voltages.empty());
    for (std::size_t index = 1; index < voltages.size(); ++index) {
        EXPECT_LT(voltages[index - 1].time, voltages[index].time);
    }
    EXPECT_NEAR(voltages.back().value, 2.5, 1e-6);
}

TEST(SpiceSimulatorTests, RecentCurrentsFollowInputChangesInOrder)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    const bool started = startAndAwaitOutput(simulator);
    simulator.setInput("VIN", 5.0);
    const bool settled = awaitOutput(simulator, 2.5);

    const auto currents = simulator.recentCurrents("vin");

    EXPECT_TRUE(started) << simulator.lastError();
    EXPECT_TRUE(settled) << simulator.lastError();
    ASSERT_FALSE(currents.empty());
    for (std::size_t index = 1; index < currents.size(); ++index) {
        EXPECT_LT(currents[index - 1].time, currents[index].time);
    }
    EXPECT_NEAR(currents.back().value, -0.0025, 1e-8);
}

TEST(SpiceSimulatorTests, StopClearsRecentSamples)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    const bool started = startAndAwaitOutput(simulator);
    const auto beforeStop = simulator.recentValues("out");

    simulator.stop();
    const auto afterStop = simulator.recentValues("out");

    EXPECT_TRUE(started) << simulator.lastError();
    EXPECT_FALSE(beforeStop.empty());
    EXPECT_TRUE(afterStop.empty());
}

TEST(SpiceSimulatorTests, LongRunCapsRecentSamplesToFiveHundredOverFiveSeconds)
{
    SpiceSimulator simulator(ZENER_SPICE_WORKER_PATH);
    simulator.start(endlessNetlist());

    const bool advanced = advanceUntil(simulator, [&] {
        const auto series = simulator.recentValues("out");
        return !series.empty() && series.back().time >= 5.2;
    });
    const auto series = simulator.recentValues("out");

    EXPECT_TRUE(advanced) << simulator.lastError();
    ASSERT_FALSE(series.empty());
    EXPECT_LE(series.size(), 500U);
    const double span = series.back().time - series.front().time;
    EXPECT_LE(span, 5.0);
    EXPECT_GE(span, 4.9);
    for (std::size_t index = 1; index < series.size(); ++index) {
        EXPECT_LT(series[index - 1].time, series[index].time);
    }
}

}
