#include "LiveRun.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <iterator>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

using zener::sim::defaultRingCapacity;
using zener::sim::SimClient;
using zener::sim::Streaming;
using zener::sim::ipc::Limit;
using zener::sim::ipc::Mode;
using zener::sim::ipc::Overload;
using zener::sim::ipc::Quantity;
using zener::sim::ipc::RunState;
using zener::sim::test::patience;
using zener::sim::test::pollUntil;
using zener::sim::test::Samples;

class OverloadTests : public ::testing::Test {
protected:
    void watch(std::vector<std::string> circuit, std::vector<Limit> limits, double seconds)
    {
        circuit.insert(circuit.begin(), "Overload");
        circuit.insert(circuit.end(), {".tran 20u 1e6 0 20u", ".end"});
        SimClient client{ZENER_SPICE_WORKER_PATH, std::move(circuit), defaultRingCapacity, {}, Mode::Accurate,
                         Streaming{.reducedInterval = 0.01}, std::move(limits)};
        const bool reached = pollUntil(client, patience, [&](const Samples& samples) {
            std::ranges::move(client.takeOverloads(), std::back_inserter(overloads));
            return !samples.empty() && samples.back().simTimeSeconds >= seconds;
        });
        EXPECT_TRUE(reached) << client.lastError();
        state = client.state();
        error = client.lastError();
    }

    std::set<std::uint32_t> overloadedLimits() const
    {
        std::set<std::uint32_t> limits;
        std::ranges::transform(overloads, std::inserter(limits, limits.end()), &Overload::limit);
        return limits;
    }

    double shortestGap() const
    {
        double shortest = 1e9;
        for (std::size_t index = 1; index < overloads.size(); ++index) {
            shortest = std::min(shortest, overloads[index].timeSeconds - overloads[index - 1].timeSeconds);
        }
        return shortest;
    }

    std::vector<Overload> overloads;
    RunState state{};
    std::string error;
};

TEST_F(OverloadTests, PeakOfACoilShorterThanASampleIsReported)
{
    const std::vector<std::string> coil{
        "V1 supply 0 12",       "L1 supply inner 100m", "R1 inner drain 100", "VG gate 0 PULSE(5 0 12m 1u 1u 1 2)",
        "M1 drain gate 0 MX",   ".model MX VDMOS(NCHAN VTO=2.1 KP=0.3 BV=70 IBV=1e-5)"};

    watch(coil, {{.quantity = Quantity::Voltage, .signal = "drain", .reference = "0", .maximum = 60.0}}, 0.2);

    ASSERT_EQ(overloadedLimits(), std::set<std::uint32_t>{0U});
    EXPECT_GT(overloads.front().value, 60.0);
    EXPECT_NEAR(overloads.front().timeSeconds, 0.012, 0.001);
}

TEST_F(OverloadTests, HighestValueOfAnEndedPeakIsReported)
{
    watch({"V1 a 0 PULSE(0 100 10m 1m 1m 1m 10)", "R1 a 0 1k"},
          {{.quantity = Quantity::Voltage, .signal = "a", .reference = "0", .maximum = 60.0}}, 0.3);

    ASSERT_FALSE(overloads.empty());
    EXPECT_NEAR(overloads.back().value, 100.0, 1.0);
}

TEST_F(OverloadTests, PowerIsReportedAfterHeatingSlowly)
{
    watch({"V1 a 0 5", "R1 a 0 100", ".save @r1[p]"},
          {{.quantity = Quantity::Power, .signal = "@r1[p]", .maximum = 0.125}}, 1.1);

    ASSERT_FALSE(overloads.empty());
    EXPECT_GT(overloads.front().timeSeconds, 0.5);
    EXPECT_LT(overloads.front().timeSeconds, 1.0);
}

TEST_F(OverloadTests, OnlyALastingCurrentIsReported)
{
    watch({"V1 a 0 PULSE(0 2 10m 1u 1u 1m 10)", "R1 a 0 1", "V2 b 0 2", "R2 b 0 1", ".save @r1[i] @r2[i]"},
          {{.quantity = Quantity::Current, .signal = "@r1[i]", .maximum = 1.0},
           {.quantity = Quantity::Current, .signal = "@r2[i]", .maximum = 1.0}},
          0.2);

    EXPECT_EQ(overloadedLimits(), std::set<std::uint32_t>{1U});
}

TEST_F(OverloadTests, VoltageIsTheDifferenceBetweenItsNodes)
{
    watch({"V1 high 0 50", "V2 middle 0 45", "V3 low 0 30", "R1 high middle 1k", "R2 middle low 1k"},
          {{.quantity = Quantity::Voltage, .signal = "high", .reference = "middle", .maximum = 10.0},
           {.quantity = Quantity::Voltage, .signal = "high", .reference = "low", .maximum = 10.0}},
          0.1);

    EXPECT_EQ(overloadedLimits(), std::set<std::uint32_t>{1U});
}

TEST_F(OverloadTests, NegativeValueExceedsOnlyALimitOfEitherSign)
{
    watch({"V1 a 0 -10", "R1 a 0 1k"},
          {{.quantity = Quantity::Voltage, .signal = "a", .reference = "0", .maximum = 5.0},
           {.quantity = Quantity::Voltage, .signal = "a", .reference = "0", .maximum = 5.0, .eitherSign = true}},
          0.1);

    EXPECT_EQ(overloadedLimits(), std::set<std::uint32_t>{1U});
}

TEST_F(OverloadTests, AlternatingCurrentExceedsOnlyALimitOfEitherSign)
{
    watch({"V1 a 0 SIN(0 2 1k)", "R1 a 0 1", ".save @r1[i]"},
          {{.quantity = Quantity::Current, .signal = "@r1[i]", .maximum = 1.0},
           {.quantity = Quantity::Current, .signal = "@r1[i]", .maximum = 1.0, .eitherSign = true}},
          0.1);

    EXPECT_EQ(overloadedLimits(), std::set<std::uint32_t>{1U});
}

TEST_F(OverloadTests, NumberedNodeIsWatched)
{
    watch({"V1 1 0 10", "R1 1 0 1k"},
          {{.quantity = Quantity::Voltage, .signal = "1", .reference = "0", .maximum = 5.0}}, 0.1);

    ASSERT_FALSE(overloads.empty());
    EXPECT_NEAR(overloads.front().value, 10.0, 0.1);
}

TEST_F(OverloadTests, LastingOverloadIsReportedAtMostEveryHundredMilliseconds)
{
    watch({"V1 a 0 5", "R1 a 0 100", ".save @r1[p]"},
          {{.quantity = Quantity::Power, .signal = "@r1[p]", .maximum = 0.125}}, 5.0);

    ASSERT_GT(overloads.size(), 1U);
    EXPECT_NEAR(overloads.back().value, 0.25, 0.0125);
    EXPECT_GE(shortestGap(), 0.0999);
}

TEST_F(OverloadTests, UnknownSignalIsNamedAndTheOtherLimitIsStillWatched)
{
    watch({"V1 a 0 10", "R1 a 0 1k"},
          {{.quantity = Quantity::Voltage, .signal = "missing", .reference = "0", .maximum = 5.0},
           {.quantity = Quantity::Voltage, .signal = "a", .reference = "0", .maximum = 5.0}},
          0.1);

    EXPECT_NE(error.find("missing"), std::string::npos) << error;
    EXPECT_EQ(overloadedLimits(), std::set<std::uint32_t>{1U});
    EXPECT_EQ(state, RunState::Running);
}

}
