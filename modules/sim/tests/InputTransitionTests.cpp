#include "InputTransition.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

namespace {

using zener::sim::SimClient;
using zener::sim::test::collectChange;
using zener::sim::test::collectFor;
using zener::sim::test::jumpVolts;
using zener::sim::test::jumpWindowSeconds;
using zener::sim::test::Samples;
using zener::sim::test::samplesOf;
using zener::sim::test::switchedRcNetlist;
using zener::sim::test::worstJumpError;

constexpr double longestRampStepSeconds = 2e-6;
constexpr double roundingSeconds = 1e-12;

std::vector<std::string> dividerNetlist()
{
    return {"Switched divider", "VIN in 0 dc 0 external", "R1 in out 1k", "R2 out 0 1k", ".tran 100u 100 0 100u",
            ".end"};
}

TEST(InputTransitionTests, RampOfAnInputChangeIsStreamedInShortSteps)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, dividerNetlist());
    const Samples settled = collectFor(client, jumpWindowSeconds);
    ASSERT_FALSE(settled.empty()) << client.lastError();

    const Samples input = samplesOf(client, collectChange(client, settled, jumpVolts), "in");
    std::size_t insideTheRamp = 0;
    double longestStep = 0.0;
    for (std::size_t index = 1; index < input.size(); ++index) {
        if (input[index].value > 0.0 && input[index - 1].value < jumpVolts) {
            insideTheRamp += input[index].value < jumpVolts ? 1U : 0U;
            longestStep = std::max(longestStep, input[index].simTimeSeconds - input[index - 1].simTimeSeconds);
        }
    }

    EXPECT_GT(insideTheRamp, 0U);
    EXPECT_GT(longestStep, 0.0);
    EXPECT_LE(longestStep, longestRampStepSeconds + roundingSeconds);
}

TEST(InputTransitionTests, AccurateModeFollowsTheAnalyticalResponseToAbruptChanges)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, switchedRcNetlist("20u"));

    const double worst = worstJumpError(client, 5);

    EXPECT_LE(worst, 0.02) << client.lastError();
}

}
