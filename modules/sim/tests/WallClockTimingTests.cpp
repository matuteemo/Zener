#include "LiveRun.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace {

using namespace std::chrono_literals;

using zener::sim::SimClient;
using zener::sim::ipc::RunState;
using zener::sim::test::awaitSamples;
using zener::sim::test::awaitState;
using zener::sim::test::Clock;
using zener::sim::test::patience;
using zener::sim::test::pollUntil;
using zener::sim::test::referenceNetlist;
using zener::sim::test::Samples;

constexpr auto wakeLimit = 50ms;
constexpr double speedTolerancePoints = 5.0;

struct Speed {
    double measuredPercent{0.0};
    double reportedPercent{0.0};
};

Speed runForTwoSeconds(SimClient& client)
{
    double firstSimTime = 0.0;
    double lastSimTime = 0.0;
    pollUntil(client, patience, [&](const Samples& samples) {
        firstSimTime = samples.empty() ? 0.0 : samples.back().simTimeSeconds;
        return !samples.empty() && client.percentRealTime() > 0.0;
    });
    double reportedSum = 0.0;
    int reports = 0;
    const auto start = Clock::now();
    pollUntil(client, 2s, [&](const Samples& samples) {
        lastSimTime = samples.empty() ? lastSimTime : samples.back().simTimeSeconds;
        reportedSum += client.percentRealTime();
        ++reports;
        return false;
    });
    const double wallSeconds = std::chrono::duration<double>(Clock::now() - start).count();
    const Speed speed{100.0 * (lastSimTime - firstSimTime) / wallSeconds, reportedSum / reports};
    client.stop(patience);
    return speed;
}

std::vector<std::string> longStepNetlist()
{
    return {"Steps of several seconds", "V1 in 0 dc 1", "R1 in 0 1k", ".tran 10 1000 0 10", ".end"};
}

TEST(WallClockTimingTests, LightLoadRunsInRealTime)
{
    SimClient client(ZENER_SPICE_WORKER_PATH,
                     referenceNetlist("inverting_opamp_stage.cir", ".tran 20u 100 0 20u"));

    const Speed speed = runForTwoSeconds(client);

    EXPECT_NEAR(speed.measuredPercent, 100.0, 5.0) << client.lastError();
    EXPECT_NEAR(speed.reportedPercent, speed.measuredPercent, speedTolerancePoints);
}

TEST(WallClockTimingTests, HeavyLoadReportsItsSlowMotion)
{
    SimClient client(ZENER_SPICE_WORKER_PATH,
                     referenceNetlist("heavy_load_ladder.cir", ".tran 20u 100 0 20u"));

    const Speed speed = runForTwoSeconds(client);

    EXPECT_GT(speed.reportedPercent, 0.0) << client.lastError();
    EXPECT_LT(speed.reportedPercent, 90.0);
    EXPECT_NEAR(speed.reportedPercent, speed.measuredPercent, speedTolerancePoints);
}

TEST(WallClockTimingTests, PauseWakesAWaitingWorker)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, longStepNetlist());
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();
    std::this_thread::sleep_for(1s);

    const auto start = Clock::now();
    client.pause();
    const bool paused = awaitState(client, RunState::Paused);
    const auto elapsed = Clock::now() - start;

    EXPECT_TRUE(paused);
    EXPECT_LT(elapsed, wakeLimit);
}

TEST(WallClockTimingTests, StopWakesAWaitingWorker)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, longStepNetlist());
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();
    std::this_thread::sleep_for(1s);
    client.poll();
    const RunState stateBeforeStop = client.state();

    const auto start = Clock::now();
    const std::optional<int> exitCode = client.stop(patience);
    const auto elapsed = Clock::now() - start;

    EXPECT_EQ(stateBeforeStop, RunState::Running);
    EXPECT_EQ(exitCode, 0);
    EXPECT_LT(elapsed, wakeLimit);
}

}
