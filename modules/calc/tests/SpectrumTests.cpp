#include "Signals.hpp"

#include <zener/calc/Spectrum.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace {

using zener::calc::mostSpectrumPoints;
using zener::calc::Spectrum;
using zener::calc::spectrumOf;
using zener::calc::samples::sine;
using zener::calc::samples::square;
using zener::calc::samples::values;

constexpr double sampleRate = 50e3;

double highestAround(const Spectrum& spectrum, double frequency)
{
    const auto center = static_cast<std::size_t>(std::llround(frequency / spectrum.resolution));
    double highest = 0.0;
    for (std::size_t line = center - 2; line <= center + 2; ++line) {
        highest = std::max(highest, spectrum.amplitudes.at(line));
    }
    return highest;
}

int separatePeaks(const std::vector<double>& amplitudes)
{
    const double half = std::ranges::max(amplitudes) / 2.0;
    int peaks = 0;
    for (std::size_t line = 1; line + 1 < amplitudes.size(); ++line) {
        const bool isPeak = amplitudes[line] > amplitudes[line - 1] && amplitudes[line] >= amplitudes[line + 1];
        peaks += isPeak && amplitudes[line] > half ? 1 : 0;
    }
    return peaks;
}

class SpectrumFrequencyTests : public ::testing::TestWithParam<double> {};

TEST_P(SpectrumFrequencyTests, PeakOfASineIsExactBetweenTwoLines)
{
    const auto signal = values(sine(1.0, GetParam()), sampleRate, 16384);

    const auto spectrum = spectrumOf(signal, sampleRate, 16384);

    ASSERT_TRUE(spectrum.has_value());
    ASSERT_TRUE(spectrum->highestPeak.has_value());
    EXPECT_NEAR(spectrum->highestPeak->frequency, GetParam(), 0.1);
    EXPECT_NEAR(spectrum->highestPeak->amplitude, 1.0, 0.01);
}

INSTANTIATE_TEST_SUITE_P(BetweenTwoLines, SpectrumFrequencyTests,
                         ::testing::Values(1000.0, 1000.5, 1001.0, 1001.5, 1002.0, 1002.5, 1003.0));

TEST(SpectrumTests, LinesGoFromZeroToHalfTheSampleRate)
{
    const auto signal = values(sine(1.0, 1000.0), sampleRate, 16384);

    const auto spectrum = spectrumOf(signal, sampleRate, 16384);

    ASSERT_TRUE(spectrum.has_value());
    EXPECT_EQ(spectrum->points, 16384U);
    EXPECT_NEAR(spectrum->resolution, 3.0518, 0.001);
    EXPECT_NEAR(spectrum->resolution * static_cast<double>(spectrum->amplitudes.size() - 1), 25e3, 5.0);
}

TEST(SpectrumTests, MeanIsNotThePeak)
{
    const auto signal = values(sine(1.0, 1000.0, 5.0), sampleRate, 16384);

    const auto spectrum = spectrumOf(signal, sampleRate, 16384);

    ASSERT_TRUE(spectrum.has_value());
    ASSERT_TRUE(spectrum->highestPeak.has_value());
    EXPECT_NEAR(spectrum->amplitudes.at(0), 5.0, 0.05);
    EXPECT_NEAR(spectrum->highestPeak->frequency, 1000.0, 0.1);
}

TEST(SpectrumTests, MorePointsSeparateCloseFrequencies)
{
    const auto first = sine(1.0, 1000.0);
    const auto second = sine(1.0, 1005.0);
    const auto signal = values([&](double time) { return first(time) + second(time); }, sampleRate, 65536);

    const auto fine = spectrumOf(signal, sampleRate, 65536);
    const auto coarse = spectrumOf(signal, sampleRate, 4096);

    ASSERT_TRUE(fine.has_value());
    ASSERT_TRUE(coarse.has_value());
    EXPECT_EQ(separatePeaks(fine->amplitudes), 2);
    EXPECT_EQ(separatePeaks(coarse->amplitudes), 1);
}

TEST(SpectrumTests, SquareSignalHasItsOddHarmonics)
{
    constexpr double fastRate = 500e3;
    const auto signal = values(square(-1.0, 1.0, 1000.0), fastRate, 65536);

    const auto spectrum = spectrumOf(signal, fastRate, 65536);

    ASSERT_TRUE(spectrum.has_value());
    ASSERT_TRUE(spectrum->highestPeak.has_value());
    EXPECT_NEAR(spectrum->highestPeak->amplitude, 1.2732, 0.0127);
    EXPECT_NEAR(highestAround(*spectrum, 1000.0), 1.2732, 0.2037);
    EXPECT_NEAR(highestAround(*spectrum, 3000.0), 0.4244, 0.0679);
    EXPECT_NEAR(highestAround(*spectrum, 5000.0), 0.2546, 0.0407);
    EXPECT_LT(highestAround(*spectrum, 2000.0), 0.02);
}

TEST(SpectrumTests, LargestSpectrumIsComputed)
{
    const auto signal = values(sine(1.0, 1000.0), sampleRate, mostSpectrumPoints);

    const auto spectrum = spectrumOf(signal, sampleRate, mostSpectrumPoints);

    ASSERT_TRUE(spectrum.has_value());
    EXPECT_NEAR(spectrum->resolution, 0.1907, 0.0001);
    ASSERT_TRUE(spectrum->highestPeak.has_value());
    EXPECT_NEAR(spectrum->highestPeak->amplitude, 1.0, 0.01);
}

TEST(SpectrumTests, FewerSamplesUseTheLargestPowerOfTwo)
{
    const auto signal = values(sine(1.0, 1000.0), sampleRate, 40000);

    const auto spectrum = spectrumOf(signal, sampleRate, mostSpectrumPoints);

    ASSERT_TRUE(spectrum.has_value());
    EXPECT_EQ(spectrum->points, 32768U);
}

TEST(SpectrumTests, LatestValuesAreTheOnesUsed)
{
    auto signal = values(sine(1.0, 5000.0), sampleRate, 4096);
    const auto latest = values(sine(1.0, 1000.0), sampleRate, 4096);
    signal.insert(signal.end(), latest.begin(), latest.end());

    const auto spectrum = spectrumOf(signal, sampleRate, 4096);

    ASSERT_TRUE(spectrum.has_value());
    ASSERT_TRUE(spectrum->highestPeak.has_value());
    EXPECT_NEAR(spectrum->highestPeak->frequency, 1000.0, 1.0);
}

TEST(SpectrumTests, ConstantSignalHasNoPeak)
{
    const std::vector<double> signal(4096, 5.0);

    const auto spectrum = spectrumOf(signal, sampleRate, 4096);

    ASSERT_TRUE(spectrum.has_value());
    EXPECT_FALSE(spectrum->highestPeak.has_value());
}

TEST(SpectrumTests, SixteenSamplesAreTheFewestAccepted)
{
    const std::vector<double> enough(16, 1.0);
    const std::vector<double> few(15, 1.0);

    EXPECT_TRUE(spectrumOf(enough, sampleRate, 4096).has_value());
    EXPECT_FALSE(spectrumOf(few, sampleRate, 4096).has_value());
    EXPECT_FALSE(spectrumOf({}, sampleRate, 4096).has_value());
}

TEST(SpectrumTests, PeakIsSearchedOnlyUpToItsLimit)
{
    const auto high = sine(1.0, 23e3);
    const auto low = sine(0.1, 1000.0);
    const auto signal = values([&](double time) { return high(time) + low(time); }, sampleRate, 16384);

    const auto spectrum = spectrumOf(signal, sampleRate, 16384, 20e3);

    ASSERT_TRUE(spectrum.has_value());
    ASSERT_TRUE(spectrum->highestPeak.has_value());
    EXPECT_NEAR(spectrum->highestPeak->frequency, 1000.0, 0.1);
    EXPECT_NEAR(spectrum->highestPeak->amplitude, 0.1, 0.001);
    EXPECT_NEAR(highestAround(*spectrum, 23e3), 1.0, 0.15);
}

}
