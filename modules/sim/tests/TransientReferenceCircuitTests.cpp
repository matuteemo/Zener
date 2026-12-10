#include "WorkerProcess.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <ostream>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;

using zener::sim_worker::test::Csv;
using zener::sim_worker::test::parseCsv;
using zener::sim_worker::test::readFile;
using zener::sim_worker::test::WorkerRun;

double interpolate(const Csv& csv, const std::string& name, double time)
{
    const std::vector<double> times = csv.column("time");
    const std::vector<double> values = csv.column(name);
    if (times.empty() || values.size() != times.size() || time < times.front() || time > times.back()) {
        ADD_FAILURE() << "cannot sample " << name << " at " << time;
        return NAN;
    }
    const auto right = static_cast<std::size_t>(std::ranges::lower_bound(times, time) - times.begin());
    if (times[right] == time) {
        return values[right];
    }
    const std::size_t left = right - 1;
    const double fraction = (time - times[left]) / (times[right] - times[left]);
    return values[left] + fraction * (values[right] - values[left]);
}

class TransientReferenceCircuitTests : public zener::sim_worker::test::WorkerProcessTest {
protected:
    Csv simulateReference(const std::string& circuit) const
    {
        const WorkerRun run = simulate(fs::path(ZENER_REFERENCE_CIRCUITS_DIR) / circuit);

        EXPECT_TRUE(run.exited);
        EXPECT_EQ(run.exitCode, 0) << run.errors;
        EXPECT_EQ(run.errors, "");
        return parseCsv(readFile(output()));
    }
};

struct ChargeSample {
    double timeSeconds;
    double capacitorVolts;
};

void PrintTo(const ChargeSample& sample, std::ostream* stream)
{
    *stream << sample.timeSeconds * 1e3 << "ms";
}

class RcStepChargeTests : public TransientReferenceCircuitTests,
                          public ::testing::WithParamInterface<ChargeSample> {};

TEST_P(RcStepChargeTests, CapacitorVoltageMatchesExponentialCharge)
{
    const ChargeSample expected = GetParam();

    const Csv waveforms = simulateReference("rc_step_charge.cir");

    EXPECT_NEAR(interpolate(waveforms, "out", expected.timeSeconds), expected.capacitorVolts,
                0.01 * expected.capacitorVolts);
}

INSTANTIATE_TEST_SUITE_P(TransientReferenceCircuitTests, RcStepChargeTests,
                         ::testing::Values(ChargeSample{1e-3, 3.1606}, ChargeSample{2e-3, 4.3233},
                                           ChargeSample{5e-3, 4.9663}));

TEST_F(TransientReferenceCircuitTests, HalfWaveRectifierConductsAtPositivePeak)
{
    const double expectedLoadVolts = 2.3976;

    const Csv waveforms = simulateReference("half_wave_led_rectifier.cir");

    EXPECT_NEAR(interpolate(waveforms, "load", 5e-3), expectedLoadVolts, 0.01 * expectedLoadVolts);
}

TEST_F(TransientReferenceCircuitTests, HalfWaveRectifierBlocksAtNegativePeak)
{
    const double negativePeakSeconds = 15e-3;

    const Csv waveforms = simulateReference("half_wave_led_rectifier.cir");

    EXPECT_LE(std::abs(interpolate(waveforms, "v1#branch", negativePeakSeconds)), 1e-6);
    EXPECT_LE(std::abs(interpolate(waveforms, "load", negativePeakSeconds)), 1e-3);
}

}
