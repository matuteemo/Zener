#include "Signals.hpp"

#include <zener/calc/SpectrumView.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <ostream>
#include <string>
#include <vector>

namespace {

using zener::calc::decibelsOf;
using zener::calc::Magnitude;
using zener::calc::Sides;
using zener::calc::Spectrum;
using zener::calc::spectrumOf;
using zener::calc::SpectrumView;
using zener::calc::viewOf;
using zener::calc::samples::Signal;
using zener::calc::samples::sine;
using zener::calc::samples::values;

constexpr double sampleRate = 51.2e3;
constexpr std::size_t points = 16384;

Spectrum spectrumOfSignal(const Signal& signal)
{
    return spectrumOf(values(signal, sampleRate, points), sampleRate, points).value_or(Spectrum{});
}

Spectrum spectrumOfAlternatingValues()
{
    std::vector<double> signal(points, 1.0);
    for (std::size_t index = 1; index < points; index += 2) {
        signal[index] = -1.0;
    }
    return spectrumOf(signal, sampleRate, points).value_or(Spectrum{});
}

double lineAt(const SpectrumView& view, double frequency)
{
    const double position = std::round((frequency - view.firstFrequency) / view.resolution);
    const bool isInside = position >= 0.0 && position < static_cast<double>(view.lines.size());
    return isInside ? view.lines[static_cast<std::size_t>(position)] : std::numeric_limits<double>::quiet_NaN();
}

TEST(SpectrumViewTests, ToneWithTwoSidesIsDividedEqually)
{
    const auto spectrum = spectrumOfSignal(sine(1.0, 1000.0));

    const auto view = viewOf(spectrum, Sides::Two, Magnitude::Amplitude);

    ASSERT_TRUE(view.highestPeak.has_value());
    EXPECT_NEAR(view.highestPeak->frequency, 1000.0, 0.1);
    EXPECT_NEAR(view.highestPeak->value, 0.5, 0.005);
    EXPECT_NEAR(lineAt(view, 1000.0), 0.5, 0.005);
    EXPECT_NEAR(lineAt(view, -1000.0), 0.5, 0.005);
}

TEST(SpectrumViewTests, PowerOfAToneIsItsSquaredRms)
{
    const auto spectrum = spectrumOfSignal(sine(1.0, 1000.0));

    const auto one = viewOf(spectrum, Sides::One, Magnitude::Power);
    const auto two = viewOf(spectrum, Sides::Two, Magnitude::Power);

    ASSERT_TRUE(one.highestPeak.has_value());
    ASSERT_TRUE(two.highestPeak.has_value());
    EXPECT_NEAR(one.highestPeak->value, 0.5, 0.01);
    EXPECT_NEAR(lineAt(one, 1000.0), 0.5, 0.01);
    EXPECT_NEAR(two.highestPeak->value, 0.25, 0.005);
    EXPECT_NEAR(lineAt(two, 1000.0), 0.25, 0.005);
    EXPECT_NEAR(lineAt(two, -1000.0), 0.25, 0.005);
}

TEST(SpectrumViewTests, MeanIsNeverDividedNorDoubled)
{
    const auto spectrum = spectrumOfSignal([](double) { return 5.0; });

    const auto one = viewOf(spectrum, Sides::One, Magnitude::Power);
    const auto two = viewOf(spectrum, Sides::Two, Magnitude::Power);

    EXPECT_NEAR(lineAt(one, 0.0), 25.0, 0.25);
    EXPECT_NEAR(lineAt(two, 0.0), 25.0, 0.25);
}

TEST(SpectrumViewTests, HalfTheSampleRateIsNeverDividedNorDoubled)
{
    const auto spectrum = spectrumOfAlternatingValues();

    const auto one = viewOf(spectrum, Sides::One, Magnitude::Power);
    const auto two = viewOf(spectrum, Sides::Two, Magnitude::Power);

    EXPECT_NEAR(lineAt(one, 25.6e3), 1.0, 0.01);
    EXPECT_NEAR(lineAt(two, -25.6e3), 1.0, 0.01);
}

struct DecibelCase {
    std::string name;
    Magnitude magnitude;
    double value;
    double decibels;
};

void PrintTo(const DecibelCase& tested, std::ostream* output)
{
    *output << tested.name;
}

class DecibelTests : public ::testing::TestWithParam<DecibelCase> {};

TEST_P(DecibelTests, ValueIsGivenAgainstItsReference)
{
    const double decibels = decibelsOf(GetParam().value, GetParam().magnitude);

    EXPECT_NEAR(decibels, GetParam().decibels, 0.01);
}

INSTANTIATE_TEST_SUITE_P(EveryReference, DecibelTests,
                         ::testing::Values(DecibelCase{"Amplitude", Magnitude::Amplitude, 0.1, -20.0},
                                           DecibelCase{"Power", Magnitude::Power, 0.5, -3.01},
                                           DecibelCase{"Nothing", Magnitude::Power, 0.0, -120.0}),
                         [](const auto& tested) { return tested.param.name; });

}
