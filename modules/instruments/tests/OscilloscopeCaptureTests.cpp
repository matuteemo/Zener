#include "InstrumentSignals.hpp"

#include <zener/calc/Spectrum.hpp>
#include <zener/instruments/Oscilloscope.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace {

using zener::calc::spectrumOf;
using zener::contracts::ChannelSource;
using zener::contracts::Sample;
using zener::instruments::defaultOscilloscope;
using zener::instruments::Oscilloscope;
using zener::instruments::samples::constant;
using zener::instruments::samples::sine;
using zener::instruments::samples::standardStep;
using zener::instruments::samples::steps;
using zener::instruments::samples::Trace;

double highest(const Trace& trace)
{
    return trace.empty() ? std::nan("") : std::ranges::max_element(trace, {}, &Sample::value)->value;
}

double duration(const Trace& trace)
{
    return trace.empty() ? 0.0 : trace.back().time - trace.front().time;
}

class OscilloscopeCaptureTests : public ::testing::Test {
protected:
    void SetUp() override { oscilloscope.startRun(standardStep); }

    Oscilloscope oscilloscope{defaultOscilloscope()};
};

TEST_F(OscilloscopeCaptureTests, DefaultCaptureKeepsTheLatestSamples)
{
    oscilloscope.add(0, steps(constant(1.0), 0.0, 6.0));

    const auto capture = oscilloscope.capture(0);

    EXPECT_EQ(capture.size(), 262144U);
    EXPECT_NEAR(duration(capture), 5.24, 0.01);
    ASSERT_FALSE(capture.empty());
    EXPECT_NEAR(capture.back().time, 6.0, 1e-3);
}

TEST_F(OscilloscopeCaptureTests, FastCaptureIsShorter)
{
    auto settings = defaultOscilloscope();
    settings.sample_rate = 1e6;
    oscilloscope.configure(settings);
    oscilloscope.startRun(1e-6);
    oscilloscope.add(0, steps(constant(1.0), 0.0, 1.0, 1e-6));

    const auto capture = oscilloscope.capture(0);

    EXPECT_NEAR(duration(capture), 0.262, 0.001);
}

TEST_F(OscilloscopeCaptureTests, BandwidthReducesTheAmplitude)
{
    auto settings = defaultOscilloscope();
    settings.channel_1.bandwidth = 1000.0;
    oscilloscope.configure(settings);
    oscilloscope.add(0, steps(sine(1.0, 1000.0), 0.0, 0.05));
    oscilloscope.add(1, steps(sine(1.0, 1000.0), 0.0, 0.05));

    const auto limited = oscilloscope.capture(0);
    const auto full = oscilloscope.capture(1);

    ASSERT_GT(limited.size(), 1000U);
    EXPECT_NEAR(highest({limited.begin() + 500, limited.end()}), 0.7071, 0.0071);
    EXPECT_NEAR(highest(full), 1.0, 0.01);
}

TEST_F(OscilloscopeCaptureTests, SlowRateShowsAFalseFrequency)
{
    auto settings = defaultOscilloscope();
    settings.sample_rate = 1000.0;
    settings.seconds_per_division = 0.05;
    oscilloscope.configure(settings);
    oscilloscope.add(0, steps(sine(1.0, 1100.0), 0.0, 1.0));

    const auto view = oscilloscope.view(500);

    ASSERT_TRUE(view.channels[0].metrics.has_value());
    ASSERT_TRUE(view.channels[0].metrics->frequency.has_value());
    EXPECT_NEAR(*view.channels[0].metrics->frequency, 100.0, 1.0);
}

TEST_F(OscilloscopeCaptureTests, NewRunStartsAnEmptyCapture)
{
    oscilloscope.add(0, steps(constant(1.0), 0.0, 0.1));
    ASSERT_FALSE(oscilloscope.capture(0).empty());

    oscilloscope.startRun(standardStep);

    EXPECT_TRUE(oscilloscope.capture(0).empty());
}

TEST_F(OscilloscopeCaptureTests, NewSourceEmptiesOnlyItsChannel)
{
    oscilloscope.add(0, steps(constant(1.0), 0.0, 0.1));
    oscilloscope.add(1, steps(constant(2.0), 0.0, 0.1));
    auto settings = defaultOscilloscope();
    settings.channel_1.source = ChannelSource{.component_id = "R1", .pin = "1"};

    oscilloscope.configure(settings);

    EXPECT_TRUE(oscilloscope.capture(0).empty());
    EXPECT_FALSE(oscilloscope.capture(1).empty());
}

TEST_F(OscilloscopeCaptureTests, DisplaySettingsKeepTheCapture)
{
    oscilloscope.add(0, steps(constant(1.0), 0.0, 0.1));
    auto settings = defaultOscilloscope();
    settings.channel_1.volts_per_division = 5.0;
    settings.seconds_per_division = 1e-2;

    oscilloscope.configure(settings);

    EXPECT_EQ(oscilloscope.settings(), settings);
    EXPECT_FALSE(oscilloscope.capture(0).empty());
}

TEST_F(OscilloscopeCaptureTests, HigherRateWaitsForTheNextRun)
{
    auto settings = defaultOscilloscope();
    settings.sample_rate = 200e3;

    oscilloscope.configure(settings);
    const double during = oscilloscope.effectiveSampleRate();
    oscilloscope.startRun(5e-6);

    EXPECT_NEAR(during, 50e3, 1.0);
    EXPECT_NEAR(oscilloscope.effectiveSampleRate(), 200e3, 1.0);
}

TEST_F(OscilloscopeCaptureTests, LowerRateIsImmediate)
{
    auto settings = defaultOscilloscope();
    settings.sample_rate = 10e3;

    oscilloscope.configure(settings);
    oscilloscope.add(0, steps(constant(1.0), 0.0, 1.0));

    EXPECT_NEAR(oscilloscope.effectiveSampleRate(), 10e3, 1.0);
    EXPECT_NEAR(static_cast<double>(oscilloscope.capture(0).size()), 10e3, 2.0);
}

class OscilloscopeSpectrumTests : public OscilloscopeCaptureTests {
protected:
    void enable(int points)
    {
        auto settings = defaultOscilloscope();
        settings.spectrum = {.enabled = true, .points = points};
        oscilloscope.configure(settings);
    }
};

TEST_F(OscilloscopeSpectrumTests, KnownSineIsItsHighestPeak)
{
    enable(16384);
    oscilloscope.add(0, steps(sine(1.0, 1000.0), 0.0, 0.5));

    const auto input = oscilloscope.spectrumInput(0);

    ASSERT_TRUE(input.has_value());
    const auto spectrum = spectrumOf(input->values, input->sampleRate, input->points);
    ASSERT_TRUE(spectrum && spectrum->highestPeak);
    EXPECT_NEAR(spectrum->highestPeak->frequency, 1000.0, 10.0);
    EXPECT_NEAR(spectrum->highestPeak->amplitude, 1.0, 0.01);
}

TEST_F(OscilloscopeSpectrumTests, PointsChangeTheResolution)
{
    enable(262144);
    oscilloscope.add(0, steps(sine(1.0, 1000.0), 0.0, 6.0));

    const auto fine = oscilloscope.spectrumInput(0);
    enable(16384);
    const auto coarse = oscilloscope.spectrumInput(0);

    ASSERT_TRUE(fine.has_value());
    ASSERT_TRUE(coarse.has_value());
    EXPECT_EQ(fine->values.size(), 262144U);
    EXPECT_EQ(coarse->values.size(), 16384U);
    EXPECT_NEAR(fine->sampleRate / static_cast<double>(fine->points), 0.1907, 0.001);
}

TEST_F(OscilloscopeSpectrumTests, FillingCaptureGivesWhatItHas)
{
    enable(262144);
    oscilloscope.add(0, steps(sine(1.0, 1000.0), 0.0, 0.8));

    const auto input = oscilloscope.spectrumInput(0);

    ASSERT_TRUE(input.has_value());
    const auto spectrum = spectrumOf(input->values, input->sampleRate, input->points);
    ASSERT_TRUE(spectrum.has_value());
    EXPECT_EQ(spectrum->points, 32768U);
}

TEST_F(OscilloscopeSpectrumTests, DisabledSpectrumHasNoInput)
{
    enable(16384);
    oscilloscope.add(0, steps(sine(1.0, 1000.0), 0.0, 0.5));
    ASSERT_TRUE(oscilloscope.spectrumInput(0).has_value());

    oscilloscope.configure(defaultOscilloscope());

    EXPECT_FALSE(oscilloscope.spectrumInput(0).has_value());
}

}
