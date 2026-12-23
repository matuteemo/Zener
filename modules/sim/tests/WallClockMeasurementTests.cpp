#include "LiveRun.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <iostream>
#include <ostream>
#include <string>
#include <vector>

namespace {

using namespace std::chrono_literals;

using zener::sim::SimClient;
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

class WallClockMeasurementTests : public ::testing::TestWithParam<SaveCase> {};

TEST_P(WallClockMeasurementTests, ContinuousRunKeepsResidentMemoryBounded)
{
    const SaveCase saves = GetParam();
    SimClient client(ZENER_SPICE_WORKER_PATH,
                     referenceNetlist("inverting_opamp_stage.cir", ".tran 20u 100000 0 20u", saves.options));
    std::vector<long> residentMemory;

    pollUntil(client, 5min, [&](const Samples& samples) {
        const double nextRecordSeconds = 10.0 * static_cast<double>(residentMemory.size() + 1);
        if (!samples.empty() && samples.back().simTimeSeconds >= nextRecordSeconds) {
            residentMemory.push_back(residentKilobytes(client.workerPid()));
            std::cout << saves.name << ": " << nextRecordSeconds << " s, " << residentMemory.back() << " kB\n";
        }
        return residentMemory.size() == 6 || !client.lastError().empty();
    });

    EXPECT_EQ(client.lastError(), "");
    ASSERT_EQ(residentMemory.size(), 6U);
    EXPECT_GT(residentMemory.front(), 0);
    EXPECT_LE(static_cast<double>(residentMemory.back()), 1.1 * static_cast<double>(residentMemory.front()));
}

INSTANTIATE_TEST_SUITE_P(WallClockMeasurementTests, WallClockMeasurementTests,
                         ::testing::Values(SaveCase{"NoSaveLines", {}},
                                           SaveCase{"SaveLines", {".save v(out) v(in) v(inv)"}}),
                         [](const auto& instance) { return instance.param.name; });

}
