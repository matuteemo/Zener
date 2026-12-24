#include "Signals.hpp"

#include <zener/calc/LowPass.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace {

using zener::calc::LowPass;
using zener::calc::samples::sine;
using zener::calc::samples::Trace;
using zener::calc::samples::trace;
using zener::calc::samples::unevenTrace;

Trace filtered(const Trace& input, double cutoffHertz)
{
    LowPass filter{cutoffHertz};
    Trace output;
    for (const auto& sample : input) {
        output.push_back(filter.filter(sample));
    }
    return output;
}

double highestAfter(const Trace& samples, double time)
{
    double highest = -INFINITY;
    for (const auto& sample : samples) {
        highest = sample.time >= time ? std::max(highest, sample.value) : highest;
    }
    return highest;
}

double valueAt(const Trace& samples, double time)
{
    const auto found = std::ranges::find_if(samples, [time](const auto& sample) { return sample.time >= time; });
    return found == samples.end() ? std::nan("") : found->value;
}

double stepAfterTenMicroseconds(double time)
{
    return std::min(time / 1e-5, 1.0);
}

TEST(LowPassTests, SineAtTheCutoffLosesThreeDecibels)
{
    const auto input = trace(sine(1.0, 1000.0), 50e3, 0.02);

    const auto output = filtered(input, 1000.0);

    EXPECT_NEAR(highestAfter(output, 0.01), 0.7071, 0.0071);
}

TEST(LowPassTests, SlowSineIsNotChanged)
{
    const auto input = trace(sine(1.0, 10.0), 50e3, 0.2);

    const auto output = filtered(input, 1000.0);

    EXPECT_NEAR(highestAfter(output, 0.1), 1.0, 0.001);
    EXPECT_NEAR(valueAt(output, 0.1), -0.01, 0.001);
}

TEST(LowPassTests, StepRisesWithTheSameTimeConstantForEvenAndUnevenSamples)
{
    constexpr double timeConstant = 1.5915e-3;

    const auto even = filtered(trace(stepAfterTenMicroseconds, 50e3, 0.01), 100.0);
    const auto uneven = filtered(unevenTrace(stepAfterTenMicroseconds, 0.01), 100.0);

    EXPECT_NEAR(valueAt(even, timeConstant), 0.632, 0.0064);
    EXPECT_NEAR(valueAt(uneven, timeConstant), 0.632, 0.0064);
}

TEST(LowPassTests, FirstSampleStartsSettled)
{
    LowPass filter{100.0};

    const auto first = filter.filter({.time = 3.0, .value = 5.0});
    const auto second = filter.filter({.time = 3.001, .value = 5.0});

    EXPECT_DOUBLE_EQ(first.value, 5.0);
    EXPECT_DOUBLE_EQ(second.value, 5.0);
}

}
