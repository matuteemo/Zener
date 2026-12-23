#include "LiveRun.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace std::chrono_literals;

using zener::sim::defaultRingCapacity;
using zener::sim::SimClient;
using zener::sim::ipc::Channel;
using zener::sim::ipc::RunState;
using zener::sim::test::awaitSamples;
using zener::sim::test::awaitState;
using zener::sim::test::patience;
using zener::sim::test::pollUntil;
using zener::sim::test::referenceNetlist;
using zener::sim::test::Samples;

using Names = std::multiset<std::string>;

constexpr std::size_t ladderSections = 200;

class LiveLadder {
public:
    explicit LiveLadder(std::vector<std::string> selection)
        : client(ZENER_SPICE_WORKER_PATH, referenceNetlist("heavy_load_ladder.cir", ".tran 20u 100 0 20u"),
                 defaultRingCapacity, std::move(selection))
    {
    }

    Names announced() const
    {
        Names names;
        std::ranges::transform(client.channels(), std::inserter(names, names.end()), &Channel::name);
        return names;
    }

    SimClient client;
};

TEST(LiveChannelTests, SelectedChannelsAreTheOnlyOnesStreamed)
{
    LiveLadder ladder({"out", "t3"});
    std::set<std::uint32_t> streamed;

    pollUntil(ladder.client, 500ms, [&](const Samples& samples) {
        std::ranges::transform(samples, std::inserter(streamed, streamed.end()),
                               &zener::sim::ipc::StreamSample::channelId);
        return false;
    });

    EXPECT_EQ(ladder.announced(), (Names{"out", "t3"})) << ladder.client.lastError();
    EXPECT_EQ(streamed.size(), 2U);
}

TEST(LiveChannelTests, EveryChannelIsStreamedWithoutASelection)
{
    LiveLadder ladder({});

    ASSERT_TRUE(awaitSamples(ladder.client)) << ladder.client.lastError();

    EXPECT_GT(ladder.client.channels().size(), ladderSections);
    EXPECT_TRUE(ladder.announced().contains("t3"));
}

TEST(LiveChannelTests, UnknownChannelIsReportedAndTheOthersAreStreamed)
{
    LiveLadder ladder({"missing", "out"});

    const bool reported =
        pollUntil(ladder.client, patience, [&](const Samples&) { return !ladder.client.lastError().empty(); });

    EXPECT_TRUE(reported);
    EXPECT_NE(ladder.client.lastError().find("missing"), std::string::npos) << ladder.client.lastError();
    EXPECT_TRUE(awaitSamples(ladder.client));
    EXPECT_EQ(ladder.announced(), Names{"out"});
    EXPECT_EQ(ladder.client.state(), RunState::Running);
}

TEST(LiveChannelTests, RepeatedChannelIsStreamedOnceInAnyLetterCase)
{
    LiveLadder ladder({"OUT", "out"});

    ASSERT_TRUE(awaitSamples(ladder.client)) << ladder.client.lastError();

    EXPECT_EQ(ladder.announced(), Names{"out"});
    EXPECT_EQ(ladder.client.lastError(), "");
}

TEST(LiveChannelTests, SelectionWithoutAnyValidChannelFails)
{
    LiveLadder ladder({"missing"});

    EXPECT_TRUE(awaitState(ladder.client, RunState::Error));
    EXPECT_NE(ladder.client.lastError().find("missing"), std::string::npos) << ladder.client.lastError();
}

}
