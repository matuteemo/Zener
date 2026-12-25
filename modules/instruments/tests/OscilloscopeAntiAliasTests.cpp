#include "InstrumentSignals.hpp"

#include <zener/calc/Spectrum.hpp>
#include <zener/instruments/Oscilloscope.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>

namespace {

using zener::calc::Spectrum;
using zener::calc::spectrumOf;
using zener::contracts::OscilloscopeSettings;
using zener::contracts::Sample;
using zener::instruments::defaultOscilloscope;
using zener::instruments::Oscilloscope;
using zener::instruments::samples::sine;
using zener::instruments::samples::steps;

constexpr double shortStep = 5e-6;

OscilloscopeSettings settingsWithSpectrum(bool isFiltered)
{
    auto settings = defaultOscilloscope();
    settings.spectrum = {.enabled = true, .points = 16384, .anti_alias = isFiltered, .oversampling = 4};
    return settings;
}

Spectrum spectrumOfFirstChannel(const Oscilloscope& oscilloscope)
{
    const auto input = oscilloscope.spectrumInput(0);
    if (!input) {
        return {};
    }
    return spectrumOf(input->values, input->sampleRate, input->points, input->highestPeakFrequency)
        .value_or(Spectrum{});
}

TEST(OscilloscopeAntiAliasTests, FalseToneIsRemovedOnlyFromTheSpectrum)
{
    Oscilloscope oscilloscope{settingsWithSpectrum(true)};
    oscilloscope.startRun(shortStep);
    oscilloscope.add(0, steps(sine(1.0, 45e3), 0.0, 0.4, shortStep));

    const auto spectrum = spectrumOfFirstChannel(oscilloscope);
    const auto waveform = oscilloscope.capture(0);

    ASSERT_EQ(spectrum.points, 16384U);
    const auto lastValidLine = static_cast<std::ptrdiff_t>(20e3 / spectrum.resolution);
    EXPECT_LT(*std::max_element(spectrum.amplitudes.begin(), spectrum.amplitudes.begin() + lastValidLine), 1e-3);
    EXPECT_NEAR(std::ranges::max_element(waveform, {}, &Sample::value)->value, 1.0, 0.05);
}

TEST(OscilloscopeAntiAliasTests, FilterTurnedOnDuringARunStartsWithNewSamples)
{
    Oscilloscope oscilloscope{settingsWithSpectrum(false)};
    oscilloscope.startRun(shortStep);
    oscilloscope.add(0, steps(sine(1.0, 1000.0), 0.0, 0.1, shortStep));

    oscilloscope.configure(settingsWithSpectrum(true));
    const bool hasOldSamples = oscilloscope.spectrumInput(0).has_value();
    oscilloscope.add(0, steps(sine(1.0, 1000.0), 0.1, 0.2, shortStep));

    EXPECT_FALSE(hasOldSamples);
    EXPECT_EQ(oscilloscope.capture(0).size(), 10000U);
    ASSERT_TRUE(oscilloscope.spectrumInput(0).has_value());
    EXPECT_NEAR(static_cast<double>(oscilloscope.spectrumInput(0)->values.size()), 5000.0, 50.0);
}

TEST(OscilloscopeAntiAliasTests, PeakOutsideTheValidRangeIsIgnored)
{
    const auto high = sine(1.0, 23e3);
    const auto low = sine(0.1, 1000.0);
    Oscilloscope oscilloscope{settingsWithSpectrum(true)};
    oscilloscope.startRun(shortStep);
    oscilloscope.add(0, steps([&](double time) { return high(time) + low(time); }, 0.0, 0.4, shortStep));

    const auto spectrum = spectrumOfFirstChannel(oscilloscope);

    ASSERT_TRUE(spectrum.highestPeak.has_value());
    EXPECT_NEAR(spectrum.highestPeak->frequency, 1000.0, 1.0);
}

TEST(OscilloscopeAntiAliasTests, LimitsFollowTheStepOfTheRun)
{
    auto settings = settingsWithSpectrum(true);
    settings.spectrum.oversampling = 2;
    Oscilloscope oscilloscope{settings};
    oscilloscope.startRun(shortStep);

    const auto limits = oscilloscope.view(10).spectrumLimits;

    EXPECT_NEAR(limits.oversampling, 4.0, 1e-9);
    EXPECT_NEAR(limits.halfRate, 25e3, 1e-6);
    EXPECT_NEAR(limits.validUpTo.value_or(0.0), 20e3, 1e-6);
    EXPECT_NEAR(limits.protectedUpTo.value_or(0.0), 180e3, 1e-6);
}

}
