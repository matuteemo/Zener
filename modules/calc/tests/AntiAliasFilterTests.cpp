#include "Signals.hpp"

#include <zener/calc/AntiAliasFilter.hpp>
#include <zener/calc/Spectrum.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <ostream>
#include <span>
#include <string>
#include <vector>

namespace {

using zener::calc::AntiAliasFilter;
using zener::calc::Spectrum;
using zener::calc::spectrumOf;
using zener::calc::samples::sine;
using zener::calc::samples::Trace;
using zener::calc::samples::trace;
using zener::calc::samples::unevenTrace;

constexpr double pi = std::numbers::pi;
constexpr double sampleRate = 50e3;
constexpr double edge = 0.45e-6;
constexpr std::size_t points = 16384;
constexpr double seconds = 0.35;

std::vector<double> latestValues(const Trace& samples, std::size_t count)
{
    std::vector<double> result;
    for (std::size_t index = samples.size() - std::min(count, samples.size()); index < samples.size(); ++index) {
        result.push_back(samples[index].value);
    }
    return result;
}

double amplitudeAt(const std::vector<double>& values, double rate, double frequency)
{
    std::complex<double> sum{};
    for (std::size_t index = 0; index < values.size(); ++index) {
        const double position = static_cast<double>(index);
        const double weight = 1.0 - std::cos(2.0 * pi * position / static_cast<double>(values.size()));
        sum += values[index] * weight * std::polar(1.0, -2.0 * pi * frequency / rate * position);
    }
    return 2.0 * std::abs(sum) / static_cast<double>(values.size());
}

double highestLineUpTo(const Spectrum& spectrum, double highestFrequency)
{
    const auto last = static_cast<std::size_t>(highestFrequency / spectrum.resolution);
    return *std::max_element(spectrum.amplitudes.begin(),
                             spectrum.amplitudes.begin() + static_cast<std::ptrdiff_t>(last + 1));
}

double highestLineBetweenHarmonics(const Spectrum& spectrum, double fundamental, double highestFrequency)
{
    double highest = 0.0;
    for (std::size_t line = 0; static_cast<double>(line) * spectrum.resolution <= highestFrequency; ++line) {
        const double frequency = static_cast<double>(line) * spectrum.resolution;
        const bool isHarmonic = std::abs(std::remainder(frequency, fundamental)) < 50.0 && frequency > 50.0;
        highest = isHarmonic ? highest : std::max(highest, spectrum.amplitudes.at(line));
    }
    return highest;
}

Trace squareWithFastEdges(double frequency, double step)
{
    Trace samples;
    double level = 1.0;
    for (int half = 0; half * 0.5 / frequency < seconds; ++half) {
        const double start = half * 0.5 / frequency;
        const double end = (half + 1) * 0.5 / frequency;
        samples.push_back({.time = start, .value = -level});
        for (int index = 0; start + edge + index * step < end; ++index) {
            samples.push_back({.time = start + edge + index * step, .value = level});
        }
        level = -level;
    }
    return samples;
}

TEST(AntiAliasFilterTests, InputInPartsGivesTheSameResult)
{
    const auto input = unevenTrace(sine(1.0, 1000.0), 0.01);
    AntiAliasFilter whole{sampleRate, 20e-6};
    AntiAliasFilter divided{sampleRate, 20e-6};

    const auto expected = whole.filter(input);
    Trace joined;
    for (std::size_t start = 0; start < input.size(); start += 3) {
        const auto part = std::span{input}.subspan(start, std::min<std::size_t>(3, input.size() - start));
        const auto output = divided.filter(part);
        joined.insert(joined.end(), output.begin(), output.end());
    }

    EXPECT_FALSE(expected.empty());
    EXPECT_EQ(joined, expected);
}

TEST(AntiAliasFilterTests, RepeatedSamplesChangeNothing)
{
    const auto input = unevenTrace(sine(1.0, 1000.0), 0.01);
    Trace repeated;
    for (const auto& sample : input) {
        repeated.insert(repeated.end(), 2, sample);
    }
    AntiAliasFilter once{sampleRate, 20e-6};
    AntiAliasFilter twice{sampleRate, 20e-6};

    const auto expected = once.filter(input);
    const auto output = twice.filter(repeated);

    EXPECT_FALSE(expected.empty());
    EXPECT_EQ(output, expected);
}

struct FalseTone {
    std::string name;
    double frequency;
    double step;
    double rate;
    std::size_t points;
};

void PrintTo(const FalseTone& tested, std::ostream* output)
{
    *output << tested.name;
}

class AntiAliasFalseToneTests : public ::testing::TestWithParam<FalseTone> {};

TEST_P(AntiAliasFalseToneTests, ContentAboveTheRangeLeavesNoLineInIt)
{
    const auto& [name, frequency, step, rate, count] = GetParam();
    const double duration = static_cast<double>(count + 200) / rate;
    const auto input = trace(sine(1.0, frequency), 1.0 / step, duration);
    AntiAliasFilter filter{rate, step};

    const auto output = filter.filter(input);

    const auto spectrum = spectrumOf(latestValues(output, count), rate, count);
    ASSERT_TRUE(spectrum.has_value());
    EXPECT_EQ(spectrum->points, count);
    EXPECT_LT(highestLineUpTo(*spectrum, 0.4 * rate), 1e-3);
}

INSTANTIATE_TEST_SUITE_P(EveryRate, AntiAliasFalseToneTests,
                         ::testing::Values(FalseTone{"AtTheDefaultRate", 45e3, 5e-6, 50e3, points},
                                           FalseTone{"AtALowRate", 7.9e3, 20e-6, 1e3, 4096}),
                         [](const auto& tested) { return tested.param.name; });

struct KeptSine {
    std::string name;
    double frequency;
    double step;
    double tolerance;
};

void PrintTo(const KeptSine& tested, std::ostream* output)
{
    *output << tested.name;
}

class AntiAliasAccuracyTests : public ::testing::TestWithParam<KeptSine> {};

TEST_P(AntiAliasAccuracyTests, SineInsideTheRangeKeepsItsAmplitude)
{
    const auto input = trace(sine(1.0, GetParam().frequency), 1.0 / GetParam().step, seconds);
    AntiAliasFilter filter{sampleRate, GetParam().step};

    const auto output = latestValues(filter.filter(input), points);

    ASSERT_EQ(output.size(), points);
    EXPECT_NEAR(amplitudeAt(output, sampleRate, GetParam().frequency), 1.0, GetParam().tolerance);
}

INSTANTIATE_TEST_SUITE_P(EveryFactor, AntiAliasAccuracyTests,
                         ::testing::Values(KeptSine{"FactorOfFour", 19.9e3, 5e-6, 0.01},
                                           KeptSine{"FactorOfTwo", 19.9e3, 10e-6, 0.04}),
                         [](const auto& tested) { return tested.param.name; });

TEST(AntiAliasFilterTests, FastEdgesKeepTheirHarmonics)
{
    constexpr double fundamental = 1100.0;
    AntiAliasFilter filter{sampleRate, 5e-6};

    const auto output = latestValues(filter.filter(squareWithFastEdges(fundamental, 5e-6)), points);

    ASSERT_EQ(output.size(), points);
    for (double order = 1.0; order * fundamental <= 20e3; order += 2.0) {
        const double angle = pi * order * fundamental * edge;
        const double exact = 4.0 / (pi * order) * std::sin(angle) / angle;
        EXPECT_NEAR(amplitudeAt(output, sampleRate, order * fundamental), exact, 0.01 * exact) << order;
    }
}

TEST(AntiAliasFilterTests, FastEdgesLeaveNoFalseTones)
{
    constexpr double fundamental = 1100.0;
    AntiAliasFilter filter{sampleRate, 5e-6};

    const auto output = latestValues(filter.filter(squareWithFastEdges(fundamental, 5e-6)), points);

    const auto spectrum = spectrumOf(output, sampleRate, points);
    ASSERT_TRUE(spectrum.has_value());
    const double limit = 1e-3 * 4.0 / pi;
    EXPECT_GT(highestLineUpTo(*spectrum, 2000.0), 1.0);
    EXPECT_LT(highestLineBetweenHarmonics(*spectrum, fundamental, 20e3), limit);
}

}
