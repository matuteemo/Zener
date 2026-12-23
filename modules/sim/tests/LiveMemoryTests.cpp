#include "LiveRun.hpp"

#include <gtest/gtest.h>

#include <ostream>
#include <string>
#include <vector>

namespace {

using zener::sim::SimClient;
using zener::sim::test::patience;
using zener::sim::test::pollUntil;
using zener::sim::test::referenceNetlist;
using zener::sim::test::residentKilobytes;
using zener::sim::test::Samples;

struct SaveCase {
    std::string name;
    std::vector<std::string> options;
};

void PrintTo(const SaveCase& saves, std::ostream* stream)
{
    *stream << saves.name;
}

long residentAfter(SimClient& client, double simTimeSeconds)
{
    pollUntil(client, patience, [&](const Samples& samples) {
        return !samples.empty() && samples.back().simTimeSeconds >= simTimeSeconds;
    });
    return residentKilobytes(client.workerPid());
}

class LiveMemoryTests : public ::testing::TestWithParam<SaveCase> {};

TEST_P(LiveMemoryTests, ResidentMemoryDoesNotGrowWithSimulatedTime)
{
    SimClient client(ZENER_SPICE_WORKER_PATH,
                     referenceNetlist("inverting_opamp_stage.cir", ".tran 20u 100 0 20u", GetParam().options));

    const long early = residentAfter(client, 1.5);
    const long late = residentAfter(client, 5.5);

    ASSERT_GT(early, 0) << client.lastError();
    EXPECT_LE(static_cast<double>(late), 1.1 * static_cast<double>(early)) << early << " kB, then " << late << " kB";
}

INSTANTIATE_TEST_SUITE_P(LiveMemoryTests, LiveMemoryTests,
                         ::testing::Values(SaveCase{"NoSaveLines", {}},
                                           SaveCase{"SaveLines", {".save v(out) v(in) v(inv)"}}),
                         [](const auto& instance) { return instance.param.name; });

}
