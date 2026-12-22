#include <zener/library/LightOutput.hpp>

#include <gtest/gtest.h>

#include <ostream>
#include <string>

namespace {

using zener::contracts::Light;
using zener::library::brightness;

struct Reading {
    std::string name;
    double forwardCurrent;
    double brightness;
};

std::ostream& operator<<(std::ostream& stream, const Reading& reading)
{
    return stream << reading.name;
}

class LightOutputTests : public ::testing::TestWithParam<Reading> {};

TEST_P(LightOutputTests, BrightnessFollowsTheForwardCurrentWithinItsLimits)
{
    const Light light{.source = "V{ref}_sense", .nominal_current = 0.02};

    const auto result = brightness(light, GetParam().forwardCurrent);

    EXPECT_DOUBLE_EQ(result, GetParam().brightness);
}

INSTANTIATE_TEST_SUITE_P(NominalCurrentOf20Milliamperes, LightOutputTests,
                         ::testing::Values(Reading{"HalfOfTheNominalCurrent", 0.01, 0.5},
                                           Reading{"TwiceTheNominalCurrent", 0.04, 1.0},
                                           Reading{"ReverseCurrent", -0.005, 0.0}),
                         [](const auto& test) { return test.param.name; });

}
