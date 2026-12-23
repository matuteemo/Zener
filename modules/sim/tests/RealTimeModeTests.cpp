#include "InputTransition.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <string>
#include <vector>

namespace {

using namespace std::chrono_literals;

using zener::sim::defaultRingCapacity;
using zener::sim::SimClient;
using zener::sim::ipc::Mode;
using zener::sim::ipc::RunState;
using zener::sim::test::Clock;
using zener::sim::test::collectUntilFinished;
using zener::sim::test::extendedLadderNetlist;
using zener::sim::test::fundamentalAmplitude;
using zener::sim::test::pollUntil;
using zener::sim::test::Samples;
using zener::sim::test::samplesOf;
using zener::sim::test::switchedRcNetlist;
using zener::sim::test::worstJumpError;

constexpr double roundingSeconds = 1e-12;
constexpr double longestRealTimeStepSeconds = 100e-6;

struct LadderRun {
    RunState state{RunState::Error};
    std::string error;
    double wallSeconds{0.0};
    double outputAmplitude{0.0};
    double innerAmplitude{0.0};
};

LadderRun runLadder(Mode mode, const std::string& maximumStep)
{
    SimClient client(ZENER_SPICE_WORKER_PATH,
                     extendedLadderNetlist(0, ".tran " + maximumStep + " 0.5 0 " + maximumStep), defaultRingCapacity,
                     {"out", "t3"}, mode);
    const auto start = Clock::now();
    const Samples samples = collectUntilFinished(client, 60s);
    return {client.state(), client.lastError(), std::chrono::duration<double>(Clock::now() - start).count(),
            fundamentalAmplitude(samplesOf(client, samples, "out"), 1e3, 0.4),
            fundamentalAmplitude(samplesOf(client, samples, "t3"), 1e3, 0.4)};
}

double longestStep(const Samples& samples)
{
    double longest = 0.0;
    for (std::size_t index = 1; index < samples.size(); ++index) {
        longest = std::max(longest, samples[index].simTimeSeconds - samples[index - 1].simTimeSeconds);
    }
    return longest;
}

std::size_t pointsOfAFastSine(Mode mode, const std::vector<std::string>& options)
{
    std::vector<std::string> netlist{"Fast sine into an RC", "V1 in 0 SIN(0 5 20k)", "R1 in out 1k",
                                     "C1 out 0 10n"};
    netlist.insert(netlist.end(), options.begin(), options.end());
    netlist.insert(netlist.end(), {".tran 20u 0.2 0 20u", ".end"});
    SimClient client(ZENER_SPICE_WORKER_PATH, netlist, defaultRingCapacity, {"out"}, mode);
    const std::size_t points = collectUntilFinished(client, 60s).size();
    EXPECT_EQ(client.lastError(), "");
    return points;
}

TEST(RealTimeModeTests, HeavyLoadIsFasterWithTheSameAmplitudes)
{
    const LadderRun accurate = runLadder(Mode::Accurate, "20u");

    const LadderRun realTime = runLadder(Mode::RealTime, "100u");

    ASSERT_EQ(accurate.state, RunState::Idle) << accurate.error;
    EXPECT_EQ(realTime.state, RunState::Idle);
    EXPECT_EQ(realTime.error, "");
    EXPECT_GT(accurate.innerAmplitude, 0.0);
    EXPECT_LT(realTime.wallSeconds, accurate.wallSeconds);
    EXPECT_NEAR(realTime.outputAmplitude, accurate.outputAmplitude, 0.05 * accurate.outputAmplitude);
    EXPECT_NEAR(realTime.innerAmplitude, accurate.innerAmplitude, 0.05 * accurate.innerAmplitude);
}

TEST(RealTimeModeTests, SaturatedRunContinuesInSlowMotionWithinTheStepLimit)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, extendedLadderNetlist(80, ".tran 1m 100 0 1m"), defaultRingCapacity,
                     {"out"}, Mode::RealTime);
    Samples samples;

    pollUntil(client, 2s, [&](const Samples& received) {
        samples.insert(samples.end(), received.begin(), received.end());
        return false;
    });

    EXPECT_EQ(client.state(), RunState::Running) << client.lastError();
    EXPECT_GT(client.percentRealTime(), 0.0);
    EXPECT_LT(client.percentRealTime(), 95.0);
    EXPECT_GT(longestStep(samples), 0.0);
    EXPECT_LE(longestStep(samples), longestRealTimeStepSeconds + roundingSeconds);
}

TEST(RealTimeModeTests, ToleranceIsRelaxedByDefault)
{
    const std::size_t accurate = pointsOfAFastSine(Mode::Accurate, {});

    const std::size_t realTime = pointsOfAFastSine(Mode::RealTime, {});

    EXPECT_GT(realTime, 0U);
    EXPECT_LT(static_cast<double>(realTime), 0.9 * static_cast<double>(accurate));
}

TEST(RealTimeModeTests, ToleranceOfTheNetlistPrevails)
{
    const std::vector<std::string> strict{".options reltol=1e-3"};
    const auto accurate = static_cast<double>(pointsOfAFastSine(Mode::Accurate, strict));

    const auto realTime = static_cast<double>(pointsOfAFastSine(Mode::RealTime, strict));

    EXPECT_NEAR(realTime, accurate, 0.02 * accurate);
}

TEST(RealTimeModeTests, AbruptChangesFollowTheAnalyticalResponse)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, switchedRcNetlist("100u"), defaultRingCapacity, {}, Mode::RealTime);

    const double worst = worstJumpError(client, 5);

    EXPECT_LE(worst, 0.02) << client.lastError();
}

}
