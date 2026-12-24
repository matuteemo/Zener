#include "CircuitRun.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <ostream>
#include <string>
#include <vector>

namespace {

using zener::real_components::after;
using zener::real_components::amplitudeAfter;
using zener::real_components::CircuitRun;
using zener::real_components::highest;
using zener::real_components::lowest;
using zener::real_components::Node;
using zener::real_components::Part;
using zener::real_components::valueAt;

constexpr Node ground = 0;
constexpr Node input = 1;
constexpr Node secondInput = 2;
constexpr Node output = 3;
constexpr Node firstGainPin = 4;
constexpr Node secondGainPin = 5;
constexpr Node reference = 6;
constexpr Node bridgeSupply = 7;
constexpr Node negativeSupply = 8;
constexpr Node positiveSupply = 9;

constexpr double resistanceForAGainOf100 = 499.0;

Part resistor(const std::string& name, Node first, Node second, double resistance)
{
    return {name, "resistor", {first, second}, {{"resistance", resistance}}};
}

Part sine(double amplitude, double frequency)
{
    return {"V1", "ac_source", {input, ground}, {{"amplitude", amplitude}, {"frequency", frequency}}};
}

Part amplifier(Node nonInverting, Node inverting, Node referencePin = ground, Node negative = negativeSupply)
{
    return {"U1",
            "instrumentation_amplifier",
            {nonInverting, inverting, firstGainPin, secondGainPin, output, referencePin, positiveSupply, negative}};
}

std::vector<Part> supplied(std::vector<Part> parts, std::optional<double> gainResistance)
{
    parts.push_back({"V8", "dc_source", {ground, negativeSupply}, {{"voltage", 15.0}}});
    parts.push_back({"V9", "dc_source", {positiveSupply, ground}, {{"voltage", 15.0}}});
    parts.push_back(resistor("R1", output, ground, 1e4));
    if (gainResistance) {
        parts.push_back(resistor("R2", firstGainPin, secondGainPin, *gainResistance));
    }
    return parts;
}

struct GainCase {
    std::string name;
    std::optional<double> gainResistance;
    double gain;
    double tolerance;
};

void PrintTo(const GainCase& tested, std::ostream* stream)
{
    *stream << tested.name;
}

class InstrumentationAmplifierGainTests : public CircuitRun, public ::testing::WithParamInterface<GainCase> {};

TEST_P(InstrumentationAmplifierGainTests, ResistorSetsTheGain)
{
    const double amplitude = 5.0 / GetParam().gain;
    const auto parts = supplied({sine(amplitude, 20.0), amplifier(input, ground)}, GetParam().gainResistance);

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.11));

    EXPECT_NEAR(amplitudeAfter(voltage(output), 0.05) / amplitude, GetParam().gain,
                GetParam().tolerance * GetParam().gain);
}

INSTANTIATE_TEST_SUITE_P(EveryDecade, InstrumentationAmplifierGainTests,
                         ::testing::Values(GainCase{"One", std::nullopt, 1.0, 0.002},
                                           GainCase{"Ten", 5489.0, 10.0, 0.005},
                                           GainCase{"Hundred", resistanceForAGainOf100, 100.0, 0.005},
                                           GainCase{"Thousand", 49.45, 1000.0, 0.005}),
                         [](const auto& tested) { return tested.param.name; });

class InstrumentationAmplifierTests : public CircuitRun {};

TEST_F(InstrumentationAmplifierTests, CommonVoltageDoesNotMoveTheOutput)
{
    const auto parts = supplied(
        {{"V1", "pulse_source", {input, ground}, {{"high_voltage", 2.0}, {"high_time", 0.02}, {"low_time", 0.02}}},
         amplifier(input, input)},
        resistanceForAGainOf100);

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.04));

    const auto& inputs = voltage(input);
    const auto& out = voltage(output);
    EXPECT_NEAR(valueAt(inputs, 0.015) - valueAt(inputs, 0.035), 2.0, 0.01);
    EXPECT_NEAR(valueAt(out, 0.015) - valueAt(out, 0.035), 0.0, 0.01);
}

TEST_F(InstrumentationAmplifierTests, BridgeIsAmplifiedByTheGain)
{
    const auto parts = supplied({{"V1", "dc_source", {bridgeSupply, ground}},
                                 resistor("R3", bridgeSupply, secondInput, 350.0),
                                 resistor("R4", secondInput, ground, 350.0),
                                 resistor("R5", bridgeSupply, input, 350.0),
                                 resistor("R6", input, ground, 351.0),
                                 amplifier(input, secondInput)},
                                resistanceForAGainOf100);

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.02));

    const double difference = valueAt(voltage(input), 0.015) - valueAt(voltage(secondInput), 0.015);
    EXPECT_NEAR(difference, 3.57e-3, 0.02e-3);
    EXPECT_NEAR(valueAt(voltage(output), 0.015), 100.0 * difference, 5e-3);
}

TEST_F(InstrumentationAmplifierTests, OutputStaysInsideItsSupplies)
{
    const auto parts = supplied({sine(5.0, 100.0), amplifier(input, ground)}, 5489.0);

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.05));

    const auto settled = after(voltage(output), 0.02);
    EXPECT_GT(highest(settled), 13.6);
    EXPECT_LT(highest(settled), 14.0);
    EXPECT_LT(lowest(settled), -13.8);
    EXPECT_GT(lowest(settled), -14.0);
}

TEST_F(InstrumentationAmplifierTests, WeakReferenceIsMovedByTheAmplifier)
{
    const std::vector<Part> parts{{"V1", "dc_source", {input, ground}, {{"voltage", 0.1}}},
                                  {"V9", "dc_source", {positiveSupply, ground}},
                                  resistor("R1", output, ground, 1e4),
                                  resistor("R2", firstGainPin, secondGainPin, resistanceForAGainOf100),
                                  resistor("R3", positiveSupply, reference, 1e4),
                                  resistor("R4", reference, ground, 1e4),
                                  amplifier(input, ground, reference, ground)};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.02));

    EXPECT_GT(valueAt(voltage(reference), 0.015), 2.9);
}

TEST_F(InstrumentationAmplifierTests, GainOfOneThousandLosesThreeDecibelsAtTwelveKilohertz)
{
    constexpr double amplitude = 1e-3;
    const auto parts = supplied({sine(amplitude, 12e3), amplifier(input, ground)}, 49.45);

    ASSERT_NO_FATAL_FAILURE(run(parts, 4e-3, {}, 1e-6));

    EXPECT_NEAR(amplitudeAfter(voltage(output), 2e-3) / amplitude, 707.0, 14.0);
}

}
