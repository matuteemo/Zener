#include "InstrumentSignals.hpp"

#include <zener/instruments/Multimeter.hpp>

#include <gtest/gtest.h>

#include <ostream>
#include <string>

namespace {

using zener::instruments::defaultMultimeter;
using zener::instruments::MeterInput;
using zener::instruments::Multimeter;
using zener::instruments::MultimeterReading;
using zener::instruments::ReadingState;
using zener::instruments::samples::constant;
using zener::instruments::samples::sine;
using zener::instruments::samples::standardStep;
using zener::instruments::samples::steps;

constexpr double inputResistance = 10e6;

class MultimeterTests : public ::testing::Test {
protected:
    void SetUp() override { multimeter.startRun(standardStep); }

    void choose(const std::string& function)
    {
        auto settings = defaultMultimeter();
        settings.function = function;
        multimeter.configure(settings);
    }

    MultimeterReading resistanceWith(double volts, double amperes)
    {
        choose("resistance");
        multimeter.add(MeterInput::Voltage, steps(constant(volts), 0.0, 0.3));
        multimeter.add(MeterInput::TestCurrent, steps(constant(amperes), 0.0, 0.3));
        return multimeter.reading();
    }

    Multimeter multimeter{defaultMultimeter(), inputResistance};
};

TEST_F(MultimeterTests, AlternatingVoltageWithAnOffsetIsSeparated)
{
    multimeter.add(MeterInput::Voltage, steps(sine(5.0, 50.0, 1.0), 0.0, 0.5));

    const auto reading = multimeter.reading();

    EXPECT_EQ(reading.state, ReadingState::Valid);
    EXPECT_NEAR(reading.direct.value_or(0.0), 1.0, 0.01);
    EXPECT_NEAR(reading.alternating.value_or(0.0), 3.5355, 0.0354);
    EXPECT_NEAR(reading.total.value_or(0.0), 3.6742, 0.0367);
}

TEST_F(MultimeterTests, SlowSignalUsesAWholeCycle)
{
    multimeter.add(MeterInput::Voltage, steps(sine(5.0, 1.0), 0.0, 2.3));

    const auto reading = multimeter.reading();

    EXPECT_NEAR(reading.alternating.value_or(0.0), 3.5355, 0.0354);
}

TEST_F(MultimeterTests, DirectVoltageFollowsAChange)
{
    multimeter.add(MeterInput::Voltage, steps(constant(5.0), 0.0, 1.0));
    multimeter.add(MeterInput::Voltage, steps(constant(2.0), 1.0, 1.25));

    const auto reading = multimeter.reading();

    EXPECT_NEAR(reading.direct.value_or(0.0), 2.0, 0.02);
}

TEST_F(MultimeterTests, VoltageThatSettlesAfterTwoPulsesIsDirect)
{
    const auto toggled = [](double time) { return (time >= 1.0 && time < 2.0) || time >= 3.0 ? 5.0 : 0.0; };
    multimeter.add(MeterInput::Voltage, steps(toggled, 0.0, 3.25));

    const auto reading = multimeter.reading();

    EXPECT_NEAR(reading.direct.value_or(0.0), 5.0, 0.05);
    EXPECT_NEAR(reading.alternating.value_or(1.0), 0.0, 0.05);
}

TEST_F(MultimeterTests, CurrentFunctionReadsTheCurrentInput)
{
    choose("current");
    multimeter.add(MeterInput::Voltage, steps(constant(5.0), 0.0, 0.3));
    multimeter.add(MeterInput::Current, steps(constant(5e-3), 0.0, 0.3));

    const auto reading = multimeter.reading();

    EXPECT_EQ(reading.state, ReadingState::Valid);
    EXPECT_NEAR(reading.direct.value_or(0.0), 5e-3, 5e-5);
}

TEST_F(MultimeterTests, NoSamplesGiveNoValue)
{
    const auto reading = multimeter.reading();

    EXPECT_EQ(reading.state, ReadingState::NoSignal);
    EXPECT_FALSE(reading.direct.has_value());
    EXPECT_FALSE(reading.resistance.has_value());
}

TEST_F(MultimeterTests, NewRunForgetsThePreviousReading)
{
    multimeter.add(MeterInput::Voltage, steps(constant(5.0), 0.0, 0.3));
    ASSERT_EQ(multimeter.reading().state, ReadingState::Valid);

    multimeter.startRun(standardStep);

    EXPECT_EQ(multimeter.reading().state, ReadingState::NoSignal);
}

struct KnownResistance {
    double ohms;
};

void PrintTo(const KnownResistance& known, std::ostream* output)
{
    *output << known.ohms << " ohm";
}

class MultimeterResistanceTests : public MultimeterTests, public ::testing::WithParamInterface<KnownResistance> {};

TEST_P(MultimeterResistanceTests, InputResistanceIsRemovedFromTheReading)
{
    const double seen = 1.0 / (1.0 / GetParam().ohms + 1.0 / inputResistance);
    const double amperes = 1.0 / (10e3 + seen);

    const auto reading = resistanceWith(amperes * seen, amperes);

    EXPECT_EQ(reading.state, ReadingState::Valid);
    EXPECT_NEAR(reading.resistance.value_or(0.0), GetParam().ohms, GetParam().ohms * 0.01);
}

INSTANTIATE_TEST_SUITE_P(EveryMagnitude, MultimeterResistanceTests,
                         ::testing::Values(KnownResistance{1.0}, KnownResistance{10e3}, KnownResistance{1e6},
                                           KnownResistance{10e6}));

TEST_F(MultimeterTests, OpenInputIsOverRange)
{
    const double amperes = 1.0 / (10e3 + inputResistance);

    const auto reading = resistanceWith(amperes * inputResistance, amperes);

    EXPECT_EQ(reading.state, ReadingState::OverRange);
    EXPECT_FALSE(reading.resistance.has_value());
}

TEST_F(MultimeterTests, SuppliedCircuitIsPowered)
{
    const auto above = resistanceWith(2.43, -0.143e-3);
    multimeter.startRun(standardStep);
    const auto below = resistanceWith(-1.0, 0.2e-3);

    EXPECT_EQ(above.state, ReadingState::Powered);
    EXPECT_FALSE(above.resistance.has_value());
    EXPECT_EQ(below.state, ReadingState::Powered);
}

}
