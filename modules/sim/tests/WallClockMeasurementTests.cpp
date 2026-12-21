#include "LiveRun.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <ostream>
#include <string>
#include <vector>

namespace {

using namespace std::chrono_literals;

using zener::sim::SimClient;
using zener::sim::test::pollUntil;
using zener::sim::test::referenceNetlist;
using zener::sim::test::Samples;

long residentKilobytes(pid_t process)
{
    std::ifstream status("/proc/" + std::to_string(process) + "/status");
    for (std::string field; status >> field;) {
        if (field == "VmRSS:") {
            long kilobytes = 0;
            status >> kilobytes;
            return kilobytes;
        }
    }
    return 0;
}

struct MemoryStrategy {
    std::string name;
    std::vector<std::string> options;
};

void PrintTo(const MemoryStrategy& strategy, std::ostream* stream)
{
    *stream << strategy.name;
}

class WallClockMeasurementTests : public ::testing::TestWithParam<MemoryStrategy> {};

TEST_P(WallClockMeasurementTests, ContinuousRunRecordsResidentMemory)
{
    const MemoryStrategy strategy = GetParam();
    SimClient client(ZENER_SPICE_WORKER_PATH,
                     referenceNetlist("inverting_opamp_stage.cir", ".tran 20u 100000 0 20u", strategy.options));
    std::vector<long> residentMemory;

    pollUntil(client, 5min, [&](const Samples& samples) {
        const double nextRecordSeconds = 10.0 * static_cast<double>(residentMemory.size() + 1);
        if (!samples.empty() && samples.back().simTimeSeconds >= nextRecordSeconds) {
            residentMemory.push_back(residentKilobytes(client.workerPid()));
            std::cout << strategy.name << ": " << nextRecordSeconds << " s, " << residentMemory.back() << " kB\n";
        }
        return residentMemory.size() == 6 || !client.lastError().empty();
    });

    EXPECT_EQ(client.lastError(), "");
    EXPECT_EQ(residentMemory.size(), 6U);
    EXPECT_TRUE(std::ranges::all_of(residentMemory, [](long kilobytes) { return kilobytes > 0; }));
}

INSTANTIATE_TEST_SUITE_P(WallClockMeasurementTests, WallClockMeasurementTests,
                         ::testing::Values(MemoryStrategy{"FullHistory", {}},
                                           MemoryStrategy{"SaveNone", {".save none"}}),
                         [](const auto& instance) { return instance.param.name; });

}
