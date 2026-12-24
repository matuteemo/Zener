#include "CircuitRun.hpp"

#include <gtest/gtest.h>

#include <ostream>
#include <string>
#include <utility>
#include <vector>

namespace {

using zener::real_components::after;
using zener::real_components::amplitudeAfter;
using zener::real_components::CircuitRun;
using zener::real_components::highest;
using zener::real_components::lowest;
using zener::real_components::Node;
using zener::real_components::Parameters;
using zener::real_components::Part;
using zener::real_components::risesThrough;
using zener::real_components::valueAt;

constexpr Node ground = 0;
constexpr Node input = 1;
constexpr Node feedback = 2;
constexpr Node output = 3;
constexpr Node divider = 4;
constexpr Node positiveSupply = 9;
constexpr Node negativeSupply = 8;

Part sine(double amplitude, double frequency)
{
    return {"V1", "ac_source", {input, ground}, {{"amplitude", amplitude}, {"frequency", frequency}}};
}

Part resistor(std::string reference, Node first, Node second, double resistance)
{
    return {std::move(reference), "resistor", {first, second}, {{"resistance", resistance}}};
}

Part amplifier(Node nonInverting, Node inverting, Node out, Parameters parameters = {})
{
    return {"U1", "op_amp", {nonInverting, inverting, out, positiveSupply, negativeSupply}, std::move(parameters)};
}

std::vector<Part> supplied(std::vector<Part> parts)
{
    parts.push_back({"V8", "dc_source", {ground, negativeSupply}, {{"voltage", 9.0}}});
    parts.push_back({"V9", "dc_source", {positiveSupply, ground}, {{"voltage", 9.0}}});
    return parts;
}

std::vector<Part> invertingByTen(double amplitude, double frequency, Parameters parameters = {})
{
    return supplied({sine(amplitude, frequency), resistor("R1", input, feedback, 1e3),
                     resistor("R2", feedback, output, 1e4),
                     amplifier(ground, feedback, output, std::move(parameters))});
}

class OpAmpTests : public CircuitRun {};

TEST_F(OpAmpTests, InvertingAmplifierMultipliesTheSine)
{
    const auto parts = invertingByTen(0.1, 100.0);

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.05));

    EXPECT_NEAR(amplitudeAfter(voltage(output), 0.02), 1.0, 0.01);
}

TEST_F(OpAmpTests, OutputIsLimitedByItsSupplies)
{
    const auto parts = invertingByTen(5.0, 100.0);

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.05));

    const auto settled = after(voltage(output), 0.02);
    EXPECT_GT(highest(settled), 7.5);
    EXPECT_LT(highest(settled), 8.0);
    EXPECT_LT(lowest(settled), -8.0);
    EXPECT_GT(lowest(settled), -8.5);
}

TEST_F(OpAmpTests, IdealAmplifierHasTheExactGain)
{
    const auto parts = invertingByTen(0.1, 1000.0,
                                      {{"gain", 1e9},
                                       {"bandwidth", 1e9},
                                       {"slew_rate", 1e9},
                                       {"input_offset_voltage", 0.0},
                                       {"output_resistance", 1e-3},
                                       {"source_drop", 0.0},
                                       {"sink_drop", 0.0},
                                       {"source_current", 1000.0},
                                       {"sink_current", 1000.0},
                                       {"quiescent_current", 0.0}});

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.03));

    const double inputAmplitude = amplitudeAfter(voltage(input), 0.01);
    EXPECT_NEAR(amplitudeAfter(voltage(output), 0.01) / inputAmplitude, 10.0, 0.01);
}

struct FrequencyCase {
    std::string name;
    double frequency;
    double gain;
};

void PrintTo(const FrequencyCase& tested, std::ostream* stream)
{
    *stream << tested.name;
}

class OpAmpBandwidthTests : public CircuitRun, public ::testing::WithParamInterface<FrequencyCase> {};

TEST_P(OpAmpBandwidthTests, GainFallsNearTheBandwidthLimit)
{
    constexpr double amplitude = 0.02;
    const auto parts = supplied({sine(amplitude, GetParam().frequency), resistor("R1", feedback, ground, 1e3),
                                 resistor("R2", output, feedback, 100e3),
                                 amplifier(input, feedback, output, {{"bandwidth", 100e3}})});

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.06));

    EXPECT_NEAR(amplitudeAfter(voltage(output), 0.03) / amplitude, GetParam().gain, 0.015 * GetParam().gain);
}

INSTANTIATE_TEST_SUITE_P(GainOf101, OpAmpBandwidthTests,
                         ::testing::Values(FrequencyCase{"InsideTheBand", 100.0, 100.5},
                                           FrequencyCase{"AtTheCutoff", 990.0, 71.4}),
                         [](const auto& tested) { return tested.param.name; });

TEST_F(OpAmpTests, FollowerLosesThreeDecibelsAtItsBandwidth)
{
    constexpr double amplitude = 0.1;
    const auto parts =
        supplied({sine(amplitude, 1000.0), amplifier(input, output, output, {{"bandwidth", 1000.0}})});

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.05));

    EXPECT_NEAR(amplitudeAfter(voltage(output), 0.03) / amplitude, 0.7071, 0.0106);
}

struct LoadCase {
    std::string name;
    double inputVoltage;
    double positiveSupplyCurrent;
    double negativeSupplyCurrent;
};

void PrintTo(const LoadCase& tested, std::ostream* stream)
{
    *stream << tested.name;
}

class OpAmpSupplyTests : public CircuitRun, public ::testing::WithParamInterface<LoadCase> {};

TEST_P(OpAmpSupplyTests, OutputCurrentComesFromTheSupplyThatDrivesIt)
{
    const auto parts = supplied({{"V1", "dc_source", {input, ground}, {{"voltage", GetParam().inputVoltage}}},
                                 resistor("R1", output, ground, 1e3), amplifier(input, output, output)});

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.02));

    EXPECT_NEAR(-valueAt(current("V9"), 0.01), GetParam().positiveSupplyCurrent, 5e-5);
    EXPECT_NEAR(-valueAt(current("V8"), 0.01), GetParam().negativeSupplyCurrent, 5e-5);
}

INSTANTIATE_TEST_SUITE_P(FollowerWithOneKiloohm, OpAmpSupplyTests,
                         ::testing::Values(LoadCase{"DeliversCurrent", 5.0, 5.35e-3, 0.35e-3},
                                           LoadCase{"TakesCurrent", -5.0, 0.35e-3, 5.35e-3}),
                         [](const auto& tested) { return tested.param.name; });

TEST_F(OpAmpTests, LoadLowersASupplyWithInternalResistance)
{
    const std::vector<Part> parts{{"V1", "dc_source", {input, ground}, {{"voltage", 5.0}}},
                                  {"V8", "dc_source", {ground, negativeSupply}, {{"voltage", 9.0}}},
                                  {"V9", "dc_source", {positiveSupply, ground},
                                   {{"voltage", 9.0}, {"internal_resistance", 100.0}}},
                                  resistor("R1", output, ground, 1e3), amplifier(input, output, output)};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.02));

    EXPECT_NEAR(valueAt(voltage(positiveSupply), 0.01), 8.46, 0.01);
    EXPECT_NEAR(valueAt(voltage(output), 0.01), 5.0, 0.05);
}

TEST_F(OpAmpTests, OutputRisesAtTheSlewRate)
{
    const auto parts = supplied({{"V1", "pulse_source", {input, ground}, {{"high_time", 5e-3}, {"low_time", 5e-3}}},
                                 amplifier(input, output, output, {{"slew_rate", 5000.0}})});

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.02));

    const auto secondCycle = after(voltage(output), 0.008);
    const auto start = risesThrough(secondCycle, 0.5);
    const auto end = risesThrough(secondCycle, 4.5);
    ASSERT_FALSE(start.empty());
    ASSERT_FALSE(end.empty());
    EXPECT_NEAR(4.0 / (end.front() - start.front()), 5000.0, 250.0);
}

TEST_F(OpAmpTests, RelaxationOscillatorStartsByItselfAndKeepsItsFrequency)
{
    const auto parts = supplied({resistor("R1", output, feedback, 1e4),
                                 {"C1", "capacitor", {feedback, ground}},
                                 resistor("R3", output, divider, 1e4),
                                 resistor("R4", divider, ground, 1e4),
                                 amplifier(divider, feedback, output)});

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.3));

    const auto rises = risesThrough(after(voltage(output), 0.05), 0.0);
    ASSERT_GE(rises.size(), 8U);
    EXPECT_NEAR(7.0 / (rises[7] - rises[0]), 45.5, 0.91);
}

class SingleSupplyOpAmpTests : public CircuitRun {
protected:
    static std::vector<Part> follower(double inputVoltage, Node out)
    {
        return {{"V1", "dc_source", {input, ground}, {{"voltage", inputVoltage}}},
                {"V9", "dc_source", {positiveSupply, ground}},
                {"U1", "op_amp", {input, out, out, positiveSupply, ground}}};
    }
};

TEST_F(SingleSupplyOpAmpTests, OutputStaysBelowThePositiveSupply)
{
    auto parts = follower(4.8, output);
    parts.push_back(resistor("R1", output, ground, 2e3));

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.02));

    EXPECT_GT(valueAt(voltage(output), 0.01), 3.5);
    EXPECT_LT(valueAt(voltage(output), 0.01), 4.0);
}

TEST_F(SingleSupplyOpAmpTests, ShortedOutputDeliversALimitedCurrent)
{
    const auto parts = follower(4.8, ground);

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.02));

    EXPECT_GT(-valueAt(current("V9"), 0.01), 30e-3);
    EXPECT_LT(-valueAt(current("V9"), 0.01), 60e-3);
}

TEST_F(SingleSupplyOpAmpTests, OutputThatTakesCurrentStaysAboveGround)
{
    auto parts = follower(0.05, output);
    parts.push_back(resistor("R1", output, positiveSupply, 1e3));

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.02));

    EXPECT_GT(valueAt(voltage(output), 0.01), 0.5);
    EXPECT_LT(valueAt(voltage(output), 0.01), 1.0);
}

TEST_F(SingleSupplyOpAmpTests, ComparatorSwitchesBetweenItsLimits)
{
    const std::vector<Part> parts{
        {"V1", "pulse_source", {input, ground}, {{"high_voltage", 9.0}, {"high_time", 5e-3}, {"low_time", 5e-3}}},
        {"V9", "dc_source", {positiveSupply, ground}, {{"voltage", 12.0}}},
        resistor("R1", positiveSupply, divider, 1e4),
        resistor("R2", divider, ground, 1e4),
        resistor("R3", output, ground, 1e4),
        {"U1", "op_amp", {input, divider, output, positiveSupply, ground}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.03));

    EXPECT_GT(valueAt(voltage(output), 0.024), 10.0);
    EXPECT_LT(valueAt(voltage(output), 0.029), 0.1);
}

}
