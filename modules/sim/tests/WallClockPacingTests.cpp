#include "LiveRun.hpp"
#include "WorkerProcess.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <ostream>
#include <string>
#include <thread>
#include <vector>

namespace {

using namespace std::chrono_literals;

using zener::sim::SimClient;
using zener::sim::ipc::RunState;
using zener::sim::test::Clock;
using zener::sim::test::collectUntilFinished;
using zener::sim::test::fundamentalAmplitude;
using zener::sim::test::referenceNetlist;
using zener::sim::test::Samples;
using zener::sim::test::samplesOf;
using zener::sim_worker::test::Csv;
using zener::sim_worker::test::parseCsv;
using zener::sim_worker::test::readFile;
using zener::sim_worker::test::sampleAt;
using zener::sim_worker::test::WorkerRun;

constexpr double outputAmplitudeVolts = 1.0;

class WallClockPacingTests : public zener::sim_worker::test::WorkerProcessTest {};

TEST_F(WallClockPacingTests, InvertingOpAmpAmplifiesByTheResistorRatio)
{
    const double inputPeakSeconds = 5.25e-3;
    const double inputValleySeconds = 5.75e-3;

    const WorkerRun run =
        simulate(std::filesystem::path(ZENER_REFERENCE_CIRCUITS_DIR) / "inverting_opamp_stage.cir");
    ASSERT_EQ(run.exitCode, 0) << run.errors;
    const Csv waveforms = parseCsv(readFile(output()));

    EXPECT_NEAR(sampleAt(waveforms, "out", inputPeakSeconds), -outputAmplitudeVolts, 0.01 * outputAmplitudeVolts);
    EXPECT_NEAR(sampleAt(waveforms, "out", inputValleySeconds), outputAmplitudeVolts, 0.01 * outputAmplitudeVolts);
}

TEST(WallClockLiveTests, DroppedCountReportsSamplesLostToAFullRing)
{
    SimClient client(ZENER_SPICE_WORKER_PATH,
                     referenceNetlist("inverting_opamp_stage.cir", ".tran 20u 100 0 20u"), 16);

    const auto deadline = Clock::now() + zener::sim::test::patience;
    while (client.droppedCount() == 0 && Clock::now() < deadline) {
        std::this_thread::sleep_for(1ms);
    }

    EXPECT_GT(client.droppedCount(), 0U);
}

struct RealTimeCandidate {
    std::string name;
    std::string maximumStep;
    std::vector<std::string> options;
};

void PrintTo(const RealTimeCandidate& candidate, std::ostream* stream)
{
    *stream << candidate.name;
}

class WallClockCandidateTests : public ::testing::TestWithParam<RealTimeCandidate> {};

TEST_P(WallClockCandidateTests, HeavyLoadCompletesWithoutConvergenceAborts)
{
    const RealTimeCandidate candidate = GetParam();
    const std::string analysis = ".tran " + candidate.maximumStep + " 1 0 " + candidate.maximumStep;
    SimClient client(ZENER_SPICE_WORKER_PATH,
                     referenceNetlist("heavy_load_ladder.cir", analysis, candidate.options));

    const auto start = Clock::now();
    const Samples samples = collectUntilFinished(client, 60s);
    const double wallSeconds = std::chrono::duration<double>(Clock::now() - start).count();
    const double amplitude = fundamentalAmplitude(samplesOf(client, samples, "out"), 1e3, 0.9);

    EXPECT_EQ(client.state(), RunState::Idle);
    EXPECT_EQ(client.lastError(), "");
    EXPECT_GT(amplitude, 0.0);
    std::cout << candidate.name << ": " << 100.0 / wallSeconds << " % real time, amplitude error "
              << 100.0 * std::abs(amplitude / outputAmplitudeVolts - 1.0) << " %\n";
}

INSTANTIATE_TEST_SUITE_P(
    WallClockPacingTests, WallClockCandidateTests,
    ::testing::Values(RealTimeCandidate{"Accurate", "20u", {}},
                      RealTimeCandidate{"RelaxedTolerance", "20u", {".options reltol=1e-2"}},
                      RealTimeCandidate{"CoarseStep60us", "60u", {}},
                      RealTimeCandidate{"CoarseStep100us", "100u", {}},
                      RealTimeCandidate{"CoarseStep100usRelaxedTolerance", "100u", {".options reltol=1e-2"}}),
    [](const auto& instance) { return instance.param.name; });

}
