#include "ExternalSourceRegistry.hpp"

#include <gtest/gtest.h>

#include <atomic>
#include <cstdint>
#include <thread>

namespace {

using zener::sim_worker::ExternalSourceRegistry;
using zener::sim_worker::Ramp;

constexpr double rampSeconds = 10e-6;
constexpr double rampSpacingSeconds = 20e-6;
constexpr std::int64_t publishedRamps = 100000;

double rampStart(double index)
{
    return index * rampSpacingSeconds;
}

struct ReaderObservations {
    std::int64_t checkedReads{0};
    std::int64_t tornReads{0};
    std::int64_t decreasingReads{0};
    Ramp last{};
};

ReaderObservations readWhileWriting(const ExternalSourceRegistry& registry, std::atomic<bool>& started,
                                   const std::atomic<bool>& writing)
{
    ReaderObservations observations;
    started.store(true);
    while (writing.load()) {
        const Ramp ramp = registry.snapshot("vsw");
        if (ramp.to == 0.0) {
            continue;
        }
        const bool consistent = ramp.to == ramp.from + 1.0 && ramp.start == rampStart(ramp.to);
        ++observations.checkedReads;
        observations.tornReads += consistent ? 0 : 1;
        observations.decreasingReads += ramp.to < observations.last.to ? 1 : 0;
        observations.last = ramp;
    }
    observations.last = registry.snapshot("vsw");
    return observations;
}

TEST(InteractiveExternalSourceRegistryTests, ConcurrentSnapshotsAreNeverTornAndNeverGoBack)
{
    ExternalSourceRegistry registry({"vsw"});
    std::atomic<bool> started{false};
    std::atomic<bool> writing{true};
    ReaderObservations observations;

    std::thread reader([&] { observations = readWhileWriting(registry, started, writing); });
    while (!started.load()) {
        std::this_thread::yield();
    }
    for (std::int64_t index = 1; index <= publishedRamps; ++index) {
        const auto target = static_cast<double>(index);
        registry.publish("vsw", rampStart(target), target);
    }
    writing.store(false);
    reader.join();

    EXPECT_GT(observations.checkedReads, 0);
    EXPECT_EQ(observations.tornReads, 0);
    EXPECT_EQ(observations.decreasingReads, 0);
    EXPECT_DOUBLE_EQ(observations.last.to, static_cast<double>(publishedRamps));
}

TEST(InteractiveExternalSourceRegistryTests, UnpublishedSourceIsZero)
{
    ExternalSourceRegistry registry({"vsw"});

    const double value = registry.valueAt("vsw", 1e-3);

    EXPECT_DOUBLE_EQ(value, 0.0);
}

TEST(InteractiveExternalSourceRegistryTests, ChangeAtTimeZeroAppliesWithoutRamp)
{
    ExternalSourceRegistry registry({"vsw"});

    registry.publish("vsw", 0.0, 1.0);

    EXPECT_DOUBLE_EQ(registry.valueAt("vsw", 0.0), 1.0);
    EXPECT_DOUBLE_EQ(registry.valueAt("vsw", rampSeconds / 2), 1.0);
}

TEST(InteractiveExternalSourceRegistryTests, ChangeRampsLinearlyFromItsStartTime)
{
    ExternalSourceRegistry registry({"vsw"});

    registry.publish("vsw", 1e-3, 1.0);

    EXPECT_DOUBLE_EQ(registry.valueAt("vsw", 0.5e-3), 0.0);
    EXPECT_DOUBLE_EQ(registry.valueAt("vsw", 1e-3), 0.0);
    EXPECT_NEAR(registry.valueAt("vsw", 1e-3 + rampSeconds / 4), 0.25, 1e-9);
    EXPECT_NEAR(registry.valueAt("vsw", 1e-3 + rampSeconds / 2), 0.5, 1e-9);
    EXPECT_NEAR(registry.valueAt("vsw", 1e-3 + rampSeconds), 1.0, 1e-9);
    EXPECT_DOUBLE_EQ(registry.valueAt("vsw", 2e-3), 1.0);
}

TEST(InteractiveExternalSourceRegistryTests, NextChangeRampsFromTheValueAtItsStart)
{
    ExternalSourceRegistry registry({"ipot"});
    registry.publish("ipot", 0.0, 1.0);

    registry.publish("ipot", 1e-3, 0.25);

    EXPECT_DOUBLE_EQ(registry.valueAt("ipot", 1e-3), 1.0);
    EXPECT_NEAR(registry.valueAt("ipot", 1e-3 + rampSeconds / 2), 0.625, 1e-9);
    EXPECT_NEAR(registry.valueAt("ipot", 1e-3 + rampSeconds), 0.25, 1e-9);
}

TEST(InteractiveExternalSourceRegistryTests, SourcesAreIndependent)
{
    ExternalSourceRegistry registry({"vsw", "ipot"});

    registry.publish("ipot", 0.0, 0.5);

    EXPECT_DOUBLE_EQ(registry.valueAt("ipot", 1e-3), 0.5);
    EXPECT_DOUBLE_EQ(registry.valueAt("vsw", 1e-3), 0.0);
}

TEST(InteractiveExternalSourceRegistryTests, UnknownSourceReadsZero)
{
    ExternalSourceRegistry registry({"vsw"});
    registry.publish("vsw", 0.0, 1.0);

    const double value = registry.valueAt("vled", 1e-3);

    EXPECT_DOUBLE_EQ(value, 0.0);
}

}
