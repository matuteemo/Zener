#include "Signals.hpp"

#include <zener/calc/Metrics.hpp>

#include <gtest/gtest.h>

#include <numbers>

namespace {

using zener::calc::findCycles;
using zener::calc::measure;
using zener::calc::measureWholeCycles;
using zener::calc::samples::sine;
using zener::calc::samples::square;
using zener::calc::samples::Trace;
using zener::calc::samples::trace;

TEST(MetricsTests, SineWithAnOffsetHasItsExactMetrics)
{
    const auto samples = trace(sine(1.0, 1000.0, 2.0), 50e3, 0.01);

    const auto metrics = measure(samples);

    ASSERT_TRUE(metrics.has_value());
    EXPECT_NEAR(metrics->rms, 2.1213, 0.0212);
    EXPECT_NEAR(metrics->alternatingRms, 0.7071, 0.0071);
    EXPECT_NEAR(metrics->mean, 2.0, 0.02);
    EXPECT_NEAR(metrics->minimum, 1.0, 0.01);
    EXPECT_NEAR(metrics->maximum, 3.0, 0.03);
    EXPECT_NEAR(metrics->peakToPeak, 2.0, 0.02);
}

TEST(MetricsTests, UnevenSamplesWeighByTheirTime)
{
    Trace samples = trace([](double) { return 0.0; }, 1000.0, 1.0);
    const auto sparse = trace([](double) { return 1.0; }, 10.0, 1.0, 1.0);
    samples.insert(samples.end(), sparse.begin(), sparse.end());

    const auto metrics = measure(samples);

    ASSERT_TRUE(metrics.has_value());
    EXPECT_NEAR(metrics->mean, 0.5, 0.005);
}

TEST(MetricsTests, TwentySamplesInACycleGiveThePreciseRms)
{
    const auto samples = trace(sine(1.0, 2500.0), 50e3, 0.01);

    const auto metrics = measure(samples);

    ASSERT_TRUE(metrics.has_value());
    EXPECT_NEAR(metrics->rms, 1.0 / std::numbers::sqrt2, 0.0071);
}

TEST(MetricsTests, SingleSampleIsItsOwnMean)
{
    const Trace samples{{.time = 1.0, .value = 5.0}};

    const auto metrics = measure(samples);

    ASSERT_TRUE(metrics.has_value());
    EXPECT_DOUBLE_EQ(metrics->mean, 5.0);
    EXPECT_DOUBLE_EQ(metrics->rms, 5.0);
    EXPECT_DOUBLE_EQ(metrics->alternatingRms, 0.0);
}

TEST(MetricsTests, NoSamplesGiveNoMetrics)
{
    EXPECT_FALSE(measure({}).has_value());
    EXPECT_FALSE(measureWholeCycles({}).has_value());
    EXPECT_FALSE(findCycles({}).has_value());
}

TEST(MetricsTests, WholeCyclesIgnoreTheRestOfTheSamples)
{
    const auto samples = trace(sine(1.0, 1000.0), 50e3, 0.0025);

    const auto metrics = measureWholeCycles(samples);

    ASSERT_TRUE(metrics.has_value());
    EXPECT_NEAR(metrics->mean, 0.0, 0.01);
    EXPECT_NEAR(metrics->rms, 0.7071, 0.0071);
}

TEST(MetricsTests, SignalWithoutCyclesIsMeasuredWhole)
{
    const auto samples = trace([](double time) { return time; }, 1000.0, 1.0);

    const auto metrics = measureWholeCycles(samples);

    ASSERT_TRUE(metrics.has_value());
    EXPECT_NEAR(metrics->mean, 0.5, 0.005);
    EXPECT_FALSE(metrics->frequency.has_value());
    EXPECT_FALSE(metrics->period.has_value());
}

TEST(CyclesTests, FrequencyComesFromTheInterpolatedCrossings)
{
    const auto samples = trace(sine(1.0, 130.0), 50e3, 0.1);

    const auto metrics = measureWholeCycles(samples);

    ASSERT_TRUE(metrics.has_value());
    ASSERT_TRUE(metrics->frequency.has_value());
    ASSERT_TRUE(metrics->period.has_value());
    EXPECT_NEAR(*metrics->frequency, 130.0, 0.13);
    EXPECT_NEAR(*metrics->period, 7.6923e-3, 7.7e-6);
}

TEST(CyclesTests, RippleDoesNotCountAsCycles)
{
    const auto slow = square(0.0, 5.0, 100.0);
    const auto ripple = sine(0.1, 5000.0);
    const auto samples = trace([&](double time) { return slow(time) + ripple(time); }, 50e3, 0.1);

    const auto cycles = findCycles(samples);

    ASSERT_TRUE(cycles.has_value());
    EXPECT_NEAR(static_cast<double>(cycles->count) / (cycles->end - cycles->start), 100.0, 1.0);
}

TEST(CyclesTests, NumericalNoiseHasNoCycles)
{
    const auto samples = trace(sine(1e-9, 1000.0, 5.0), 50e3, 0.01);

    const auto metrics = measureWholeCycles(samples);

    ASSERT_TRUE(metrics.has_value());
    EXPECT_NEAR(metrics->mean, 5.0, 1e-6);
    EXPECT_FALSE(metrics->frequency.has_value());
}

TEST(CyclesTests, NumericalNoiseAroundZeroHasNoCycles)
{
    const auto samples = trace(sine(1e-17, 1000.0), 50e3, 0.01);

    const auto metrics = measureWholeCycles(samples);

    ASSERT_TRUE(metrics.has_value());
    EXPECT_NEAR(metrics->mean, 0.0, 1e-15);
    EXPECT_FALSE(metrics->frequency.has_value());
}

}
