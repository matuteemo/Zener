#include "InputTransition.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <iostream>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace std::chrono_literals;

using zener::sim::defaultRingCapacity;
using zener::sim::SimClient;
using zener::sim::ipc::Mode;
using zener::sim::test::Clock;
using zener::sim::test::extendedLadderNetlist;
using zener::sim::test::fundamentalAmplitude;
using zener::sim::test::pollUntil;
using zener::sim::test::referenceNetlist;
using zener::sim::test::residentKilobytes;
using zener::sim::test::Samples;
using zener::sim::test::samplesOf;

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

struct LoadCase {
    std::string name;
    int extraDecades;
    bool switchesAnInput;
};

void PrintTo(const LoadCase& load, std::ostream* stream)
{
    *stream << load.name;
}

struct LoadResult {
    std::string error;
    double percentRealTime{0.0};
    double outputAmplitude{0.0};
    double innerAmplitude{0.0};
};

LoadResult measureLoad(const LoadCase& load, Mode mode, const std::string& maximumStep)
{
    auto netlist = extendedLadderNetlist(load.extraDecades, ".tran " + maximumStep + " 100 0 " + maximumStep);
    netlist.insert(netlist.begin() + 1, {"VSW sw 0 dc 0 external", "RSW sw inv 10k"});
    SimClient client(ZENER_SPICE_WORKER_PATH, std::move(netlist), defaultRingCapacity, {"out", "t3"}, mode);
    constexpr auto duration = 3s;
    Samples collected;
    double level = 0.0;
    auto nextChange = Clock::now() + 1s;
    const auto start = Clock::now();
    pollUntil(client, duration, [&](const Samples& samples) {
        collected.insert(collected.end(), samples.begin(), samples.end());
        if (load.switchesAnInput && Clock::now() >= nextChange) {
            level = level == 0.0 ? 0.1 : 0.0;
            client.setInput("vsw", level);
            nextChange += 50ms;
        }
        return !client.lastError().empty();
    });
    const double wallSeconds = std::chrono::duration<double>(Clock::now() - start).count();
    if (collected.empty()) {
        return {client.lastError()};
    }
    const double simulated = collected.back().simTimeSeconds;
    return {client.lastError(), 100.0 * simulated / wallSeconds,
            fundamentalAmplitude(samplesOf(client, collected, "out"), 1e3, 0.1),
            fundamentalAmplitude(samplesOf(client, collected, "t3"), 1e3, 0.1)};
}

class RealTimeMeasurementTests : public ::testing::TestWithParam<LoadCase> {};

TEST_P(RealTimeMeasurementTests, RealTimeModeIsFasterWithinTheAmplitudeLimit)
{
    const LoadCase load = GetParam();

    const LoadResult accurate = measureLoad(load, Mode::Accurate, "20u");
    const LoadResult realTime = measureLoad(load, Mode::RealTime, "100u");

    const double outputError = std::abs(realTime.outputAmplitude / accurate.outputAmplitude - 1.0);
    const double innerError = std::abs(realTime.innerAmplitude / accurate.innerAmplitude - 1.0);
    std::cout << load.name << ": Accurate " << accurate.percentRealTime << " %, Real-time "
              << realTime.percentRealTime << " %, amplitude error at out " << 100.0 * outputError << " %, at t3 "
              << 100.0 * innerError << " %\n";
    EXPECT_EQ(accurate.error, "");
    EXPECT_EQ(realTime.error, "");
    EXPECT_GT(realTime.percentRealTime, accurate.percentRealTime);
    EXPECT_LT(outputError, 0.05);
    EXPECT_LT(innerError, 0.05);
}

INSTANTIATE_TEST_SUITE_P(WallClockMeasurementTests, RealTimeMeasurementTests,
                         ::testing::Values(LoadCase{"Sections200", 0, false}, LoadCase{"Sections200Switched", 0, true},
                                           LoadCase{"Sections300", 10, false},
                                           LoadCase{"Sections300Switched", 10, true}),
                         [](const auto& instance) { return instance.param.name; });

}
