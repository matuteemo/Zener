#include "LiveRun.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <string>
#include <vector>

namespace {

using namespace std::chrono_literals;

using zener::sim::defaultRingCapacity;
using zener::sim::SimClient;
using zener::sim::Streaming;
using zener::sim::ipc::Limit;
using zener::sim::ipc::Mode;
using zener::sim::ipc::Quantity;
using zener::sim::test::awaitSamples;
using zener::sim::test::pollUntil;
using zener::sim::test::Samples;

constexpr int resistors = 50;

std::vector<std::string> watchedChain()
{
    std::vector<std::string> netlist{"Chain", "V1 n0 0 SIN(0 5 1000)"};
    for (int index = 0; index < resistors; ++index) {
        const auto number = std::to_string(index);
        const auto next = index + 1 == resistors ? "0" : "n" + std::to_string(index + 1);
        netlist.push_back("R" + number + " n" + number + " " + next + " 1k");
        netlist.push_back(".save @r" + number + "[p]");
    }
    netlist.insert(netlist.end(), {".tran 20u 1e6 0 20u", ".end"});
    return netlist;
}

std::vector<Limit> powerLimits()
{
    std::vector<Limit> limits;
    for (int index = 0; index < resistors; ++index) {
        limits.push_back(
            {.quantity = Quantity::Power, .signal = "@r" + std::to_string(index) + "[p]", .maximum = 0.25});
    }
    limits.back().maximum = 1e-9;
    return limits;
}

TEST(OverloadTimingTests, FiftyWatchedResistorsRunInRealTime)
{
    SimClient client{ZENER_SPICE_WORKER_PATH, watchedChain(), defaultRingCapacity, {}, Mode::Accurate,
                     Streaming{.reducedInterval = 0.01}, powerLimits()};
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();

    pollUntil(client, 2s, [](const Samples&) { return false; });
    const auto overloads = client.takeOverloads();

    ASSERT_FALSE(overloads.empty());
    EXPECT_EQ(overloads.front().limit, resistors - 1U);
    EXPECT_GE(client.percentRealTime(), 95.0);
    EXPECT_EQ(client.droppedCount(), 0U);
}

}
