#include "LiveRun.hpp"

#include <zener/sim/SpiceSimulator.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <string>
#include <thread>
#include <vector>

namespace {

using namespace std::chrono_literals;

using zener::contracts::FullSignal;
using zener::contracts::FullStream;
using zener::contracts::Sample;
using zener::sim::defaultRingCapacity;
using zener::sim::SimClient;
using zener::sim::SpiceSimulator;
using zener::sim::Streaming;
using zener::sim::ipc::Mode;
using zener::sim::ipc::RunState;
using zener::sim::test::Clock;
using zener::sim::test::patience;
using zener::sim::test::pollUntil;
using zener::sim::test::Samples;
using zener::sim::test::samplesOf;

std::vector<std::string> chain(int resistors)
{
    std::vector<std::string> netlist{"Chain", ".save none", "V1 n0 0 SIN(0 5 1000)"};
    for (int index = 0; index < resistors; ++index) {
        const auto number = std::to_string(index);
        const auto next = index + 1 == resistors ? "0" : "n" + std::to_string(index + 1);
        netlist.push_back("R" + number + " n" + number + " k" + number + " 1k");
        netlist.push_back("VS" + number + " k" + number + " " + next + " 0");
    }
    netlist.insert(netlist.end(), {".tran 20u 1e6 0 20u", ".end"});
    return netlist;
}

Samples collect(SimClient& client, double seconds)
{
    Samples collected;
    double first = -1.0;
    pollUntil(client, patience, [&](const Samples& samples) {
        collected.insert(collected.end(), samples.begin(), samples.end());
        if (collected.empty()) {
            return false;
        }
        first = first < 0.0 ? collected.front().simTimeSeconds : first;
        return collected.back().simTimeSeconds - first >= seconds;
    });
    return collected;
}

double rateOf(const Samples& samples)
{
    if (samples.size() < 2) {
        return 0.0;
    }
    return static_cast<double>(samples.size() - 1) / (samples.back().simTimeSeconds - samples.front().simTimeSeconds);
}

class ReducedChannelTests : public ::testing::Test {
protected:
    static SimClient launch(int resistors, std::vector<std::string> fullChannels)
    {
        return {ZENER_SPICE_WORKER_PATH, chain(resistors), defaultRingCapacity, {}, Mode::Accurate,
                Streaming{.reducedInterval = 0.01, .fullChannels = std::move(fullChannels)}};
    }
};

TEST_F(ReducedChannelTests, OnlyTheFullChannelHasEveryStep)
{
    auto client = launch(3, {"n1"});

    const auto samples = collect(client, 0.5);

    EXPECT_GE(rateOf(samplesOf(client, samples, "n1")), 49e3);
    EXPECT_NEAR(rateOf(samplesOf(client, samples, "n2")), 100.0, 5.0);
}

TEST_F(ReducedChannelTests, LargeCircuitDropsNoSample)
{
    auto client = launch(50, {"n1", "n2"});
    const auto end = Clock::now() + 1s;

    while (Clock::now() < end) {
        client.poll();
        std::this_thread::sleep_for(16ms);
    }

    EXPECT_GT(client.channels().size(), 100U);
    EXPECT_EQ(client.droppedCount(), 0U);
}

TEST_F(ReducedChannelTests, AnotherFullChannelIsChosenDuringTheRun)
{
    auto client = launch(3, {"n1"});
    collect(client, 0.1);

    client.setFullChannels({"n2"});
    collect(client, 0.2);
    const auto samples = collect(client, 0.3);

    EXPECT_NEAR(rateOf(samplesOf(client, samples, "n1")), 100.0, 5.0);
    EXPECT_GE(rateOf(samplesOf(client, samples, "n2")), 49e3);
    EXPECT_EQ(client.state(), RunState::Running);
}

TEST_F(ReducedChannelTests, UnknownFullChannelIsReportedAndTheRunContinues)
{
    auto client = launch(3, {"n1"});
    collect(client, 0.1);

    client.setFullChannels({"missing"});
    const bool isReported = pollUntil(client, patience, [&](const Samples&) { return !client.lastError().empty(); });

    EXPECT_TRUE(isReported);
    EXPECT_NE(client.lastError().find("missing"), std::string::npos) << client.lastError();
    EXPECT_EQ(client.state(), RunState::Running);
    EXPECT_FALSE(collect(client, 0.05).empty());
}

double longestGap(const std::vector<Sample>& samples)
{
    double longest = 0.0;
    for (std::size_t index = 1; index < samples.size(); ++index) {
        longest = std::max(longest, samples[index].time - samples[index - 1].time);
    }
    return longest;
}

class FullStreamTests : public ::testing::Test {
protected:
    FullStream advanceFor(std::chrono::milliseconds duration)
    {
        FullStream joined;
        const auto end = Clock::now() + duration;
        while (Clock::now() < end) {
            simulator.advance();
            for (const auto& [signal, samples] : simulator.takeFullStream().samples) {
                auto& trace = joined.samples[signal];
                trace.insert(trace.end(), samples.begin(), samples.end());
            }
            std::this_thread::sleep_for(5ms);
        }
        return joined;
    }

    SpiceSimulator simulator{ZENER_SPICE_WORKER_PATH};
};

TEST_F(FullStreamTests, ChosenVoltageAndCurrentArriveWithEveryStep)
{
    const FullSignal voltage{.name = "n1", .isCurrent = false};
    const FullSignal current{.name = "VS0", .isCurrent = true};
    simulator.setFullSignals({voltage, current});
    simulator.start(chain(3));

    const auto stream = advanceFor(500ms);

    ASSERT_TRUE(stream.samples.contains(voltage));
    ASSERT_TRUE(stream.samples.contains(current));
    EXPECT_EQ(stream.samples.size(), 2U);
    EXPECT_GT(stream.samples.at(voltage).size(), 5000U);
    EXPECT_EQ(stream.samples.at(voltage).size(), stream.samples.at(current).size());
}

TEST_F(FullStreamTests, SignalChosenDuringTheRunArrivesOnlyWithEveryStep)
{
    const FullSignal chosen{.name = "n2", .isCurrent = false};
    simulator.setFullSignals({{.name = "n1", .isCurrent = false}});
    simulator.start(chain(3));
    ASSERT_FALSE(advanceFor(300ms).samples.empty());

    std::this_thread::sleep_for(100ms);
    simulator.setFullSignals({chosen});
    const auto stream = advanceFor(500ms);

    ASSERT_TRUE(stream.samples.contains(chosen));
    EXPECT_GT(stream.samples.at(chosen).size(), 1000U);
    EXPECT_LT(longestGap(stream.samples.at(chosen)), 1e-3);
}

TEST_F(FullStreamTests, NumberedNodeIsFoundByItsName)
{
    const FullSignal voltage{.name = "1", .isCurrent = false};
    simulator.setFullSignals({voltage});
    simulator.start({"Divider", ".save none", "V1 1 0 5", "R1 1 2 1k", "R2 2 0 1k", ".tran 20u 1e6 0 20u", ".end"});

    const auto stream = advanceFor(300ms);

    ASSERT_TRUE(stream.samples.contains(voltage));
    ASSERT_FALSE(stream.samples.at(voltage).empty());
    EXPECT_NEAR(stream.samples.at(voltage).back().value, 5.0, 1e-3);
    EXPECT_EQ(simulator.lastError(), "");
}

TEST_F(FullStreamTests, TakenSamplesAreNotGivenAgain)
{
    simulator.setFullSignals({{.name = "n1", .isCurrent = false}});
    simulator.start(chain(3));
    ASSERT_FALSE(advanceFor(300ms).samples.empty());
    simulator.advance();
    simulator.takeFullStream();

    const auto again = simulator.takeFullStream();

    EXPECT_TRUE(again.samples.empty());
}

TEST_F(FullStreamTests, SlowReaderMakesTheStreamIncomplete)
{
    simulator.setFullSignals({{.name = "n1", .isCurrent = false}, {.name = "n2", .isCurrent = false}});
    auto netlist = chain(3);
    netlist.at(netlist.size() - 2) = ".tran 1u 1e6 0 1u";
    simulator.start(netlist);
    const bool wasIncomplete = simulator.takeFullStream().isIncomplete;

    bool isIncomplete = false;
    for (auto pause = 500ms; !isIncomplete && pause <= 8s; pause *= 2) {
        std::this_thread::sleep_for(pause);
        simulator.advance();
        isIncomplete = simulator.takeFullStream().isIncomplete;
    }

    EXPECT_FALSE(wasIncomplete);
    EXPECT_TRUE(isIncomplete);
}

TEST_F(FullStreamTests, GraphKeepsItsHundredSamplesASecond)
{
    simulator.setFullSignals({{.name = "n1", .isCurrent = false}});
    simulator.start(chain(3));

    const auto stream = advanceFor(1000ms);
    const auto graph = simulator.recentValues("n1");

    ASSERT_GT(graph.size(), 10U);
    EXPECT_FALSE(stream.samples.empty());
    EXPECT_NEAR(static_cast<double>(graph.size() - 1) / (graph.back().time - graph.front().time), 100.0, 5.0);
}

}
