#include "Signals.hpp"

#include <zener/calc/Resampler.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <span>

namespace {

using zener::calc::Resampler;
using zener::calc::samples::sine;
using zener::calc::samples::Trace;
using zener::calc::samples::trace;
using zener::calc::samples::unevenTrace;

TEST(ResamplerTests, UnevenSamplesBecomeUniform)
{
    const auto input = unevenTrace([](double time) { return 3.0 * time; }, 0.01);
    Resampler resampler{10e3};

    const auto output = resampler.resample(input);

    ASSERT_GE(output.size(), 99U);
    for (std::size_t index = 1; index < output.size(); ++index) {
        EXPECT_NEAR(output[index].time - output[index - 1].time, 1e-4, 1e-10);
        EXPECT_NEAR(output[index].value, 3.0 * output[index].time, 1e-9);
    }
}

TEST(ResamplerTests, InputInPartsGivesTheSameResult)
{
    const auto input = unevenTrace(sine(1.0, 1000.0), 0.01);
    Resampler whole{50e3};
    Resampler divided{50e3};

    const auto expected = whole.resample(input);
    Trace joined;
    for (std::size_t start = 0; start < input.size(); start += 3) {
        const auto part = std::span{input}.subspan(start, std::min<std::size_t>(3, input.size() - start));
        const auto output = divided.resample(part);
        joined.insert(joined.end(), output.begin(), output.end());
    }

    EXPECT_FALSE(expected.empty());
    EXPECT_EQ(joined, expected);
}

TEST(ResamplerTests, LongRunKeepsTheRate)
{
    const auto input = trace([](double) { return 1.0; }, 50e3, 1.0, 1000.0);
    Resampler resampler{50e3};

    const auto output = resampler.resample(input);

    EXPECT_NEAR(static_cast<double>(output.size()), 50e3, 2.0);
}

}
