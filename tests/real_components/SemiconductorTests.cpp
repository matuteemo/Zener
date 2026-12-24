#include "CircuitRun.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <ostream>
#include <string>
#include <vector>

namespace {

using zener::real_components::after;
using zener::real_components::amplitudeAfter;
using zener::real_components::CircuitRun;
using zener::real_components::highest;
using zener::real_components::Parameters;
using zener::real_components::Part;
using zener::real_components::risesThrough;
using zener::real_components::Trace;
using zener::real_components::valueAt;

constexpr double runSeconds = 0.02;
constexpr double settled = 0.015;

struct DiodePoint {
    std::string name;
    double resistance;
    double current;
    double voltage;
};

void PrintTo(const DiodePoint& point, std::ostream* output)
{
    *output << point.name;
}

class DiodeCurveTests : public CircuitRun, public ::testing::WithParamInterface<DiodePoint> {};

TEST_P(DiodeCurveTests, VoltageFollowsTheDataSheet)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}},
                                  {"R1", "resistor", {1, 2}, {{"resistance", GetParam().resistance}}},
                                  {"D1", "diode", {2, 0}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, runSeconds));

    EXPECT_NEAR(valueAt(current("D1"), settled), GetParam().current, 0.01 * GetParam().current);
    EXPECT_NEAR(valueAt(voltage(2), settled), GetParam().voltage, 0.01 * GetParam().voltage);
}

INSTANTIATE_TEST_SUITE_P(EveryDecade, DiodeCurveTests,
                         ::testing::Values(DiodePoint{"Microampere", 4.725e6, 1e-6, 0.275},
                                           DiodePoint{"Milliampere", 4382.0, 1e-3, 0.618},
                                           DiodePoint{"HundredMilliamperes", 40.75, 0.1, 0.915}),
                         [](const auto& tested) { return tested.param.name; });

class DiodeTests : public CircuitRun {
protected:
    double rectifiedPeak(const Parameters& diode)
    {
        const std::vector<Part> parts{{"V1", "ac_source", {1, 0}, {{"frequency", 50.0}}},
                                      {"D1", "diode", {1, 2}, diode},
                                      {"R1", "resistor", {2, 0}}};
        run(parts, 0.05);
        return HasFatalFailure() ? std::nan("") : highest(after(voltage(2), 0.02));
    }
};

TEST_F(DiodeTests, ReversedDiodeBlocks)
{
    const std::vector<Part> parts{
        {"V1", "dc_source", {1, 0}}, {"R1", "resistor", {1, 2}}, {"D1", "diode", {0, 2}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, runSeconds));

    EXPECT_LT(std::abs(valueAt(current("D1"), settled)), 1e-6);
    EXPECT_NEAR(valueAt(voltage(2), settled), 5.0, 0.05);
}

TEST_F(DiodeTests, ReversedDiodeHoldsItsBreakdownVoltage)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}, {{"voltage", 12.0}}},
                                  {"R1", "resistor", {1, 2}},
                                  {"D1", "diode", {0, 2}, {{"breakdown_voltage", 5.1}}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, runSeconds));

    EXPECT_GT(valueAt(voltage(2), settled), 5.1);
    EXPECT_LT(valueAt(voltage(2), settled), 6.0);
}

TEST_F(DiodeTests, DefaultDiodeTakesItsDropFromTheRectifiedPeak)
{
    const double peak = rectifiedPeak({});

    EXPECT_GT(peak, 4.2);
    EXPECT_LT(peak, 4.4);
}

TEST_F(DiodeTests, IdealDiodeKeepsTheRectifiedPeak)
{
    const double peak = rectifiedPeak({{"emission_coefficient", 0.05}, {"series_resistance", 1e-3}});

    EXPECT_NEAR(peak, 5.0, 0.05);
}

struct GainCase {
    std::string name;
    std::string transistor;
    double supply;
    Parameters parameters;
    double baseResistance;
    double gain;
    double tolerance;
};

void PrintTo(const GainCase& gain, std::ostream* output)
{
    *output << gain.name;
}

class CurrentGainTests : public CircuitRun, public ::testing::WithParamInterface<GainCase> {};

TEST_P(CurrentGainTests, CollectorCurrentIsTheBaseCurrentMultiplied)
{
    const auto& tested = GetParam();
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}, {{"voltage", tested.supply}}},
                                  {"V2", "dc_source", {2, 0}, {{"voltage", tested.supply}}},
                                  {"R1", "resistor", {2, 3}, {{"resistance", tested.baseResistance}}},
                                  {"Q1", tested.transistor, {1, 3, 0}, tested.parameters}};

    ASSERT_NO_FATAL_FAILURE(run(parts, runSeconds));

    const double gain = -valueAt(current("V1"), settled) / valueAt(current("R1"), settled);
    EXPECT_NEAR(gain, tested.gain, tested.tolerance * tested.gain);
}

const Parameters idealTransistor{{"early_voltage", 1e9}, {"knee_current", 1e3}};
const Parameters idealPnp{{"early_voltage", 1e9}, {"knee_current", 1e3}, {"leakage_current", 1e-30}};

INSTANTIATE_TEST_SUITE_P(
    Ideal, CurrentGainTests,
    ::testing::Values(GainCase{"NpnAtLowCurrent", "npn", 5.0, idealTransistor, 867e3, 220.0, 0.01},
                      GainCase{"NpnAtHighCurrent", "npn", 5.0, idealTransistor, 8421.0, 220.0, 0.01},
                      GainCase{"PnpAtLowCurrent", "pnp", -5.0, idealPnp, 859e3, 200.0, 0.01},
                      GainCase{"PnpAtHighCurrent", "pnp", -5.0, idealPnp, 8346.0, 200.0, 0.01}),
    [](const auto& tested) { return tested.param.name; });

struct TransistorPoint {
    std::string name;
    std::string transistor;
    double supply;
    double baseResistance;
    double gain;
    double gainTolerance;
    double baseVoltage;
};

void PrintTo(const TransistorPoint& point, std::ostream* output)
{
    *output << point.name;
}

class TransistorCurveTests : public CircuitRun, public ::testing::WithParamInterface<TransistorPoint> {
protected:
    void SetUp() override
    {
        const auto& tested = GetParam();
        const std::vector<Part> parts{{"V1", "dc_source", {1, 0}, {{"voltage", tested.supply}}},
                                      {"V2", "dc_source", {2, 0}, {{"voltage", tested.supply}}},
                                      {"R1", "resistor", {2, 3}, {{"resistance", tested.baseResistance}}},
                                      {"Q1", tested.transistor, {1, 3, 0}}};
        ASSERT_NO_FATAL_FAILURE(run(parts, runSeconds));
    }
};

TEST_P(TransistorCurveTests, GainFollowsTheDataSheet)
{
    const double gain = -valueAt(current("V1"), settled) / valueAt(current("R1"), settled);

    EXPECT_NEAR(gain, GetParam().gain, GetParam().gainTolerance * GetParam().gain);
}

TEST_P(TransistorCurveTests, BaseVoltageFollowsTheDataSheet)
{
    const double baseVoltage = std::abs(valueAt(voltage(3), settled));

    EXPECT_NEAR(baseVoltage, GetParam().baseVoltage, 0.01);
}

INSTANTIATE_TEST_SUITE_P(
    BothTypes, TransistorCurveTests,
    ::testing::Values(TransistorPoint{"NpnAtOneMilliampere", "npn", 5.0, 995e3, 230.0, 0.03, 0.67},
                      TransistorPoint{"NpnAtTenMilliamperes", "npn", 5.0, 94.8e3, 222.0, 0.03, 0.73},
                      TransistorPoint{"NpnAtAHundredMilliamperes", "npn", 5.0, 6720.0, 160.0, 0.05, 0.80},
                      TransistorPoint{"PnpAtATenthOfAMilliampere", "pnp", -1.0, 440e3, 110.0, 0.05, 0.60},
                      TransistorPoint{"PnpAtOneMilliampere", "pnp", -1.0, 42.8e3, 126.0, 0.03, 0.66},
                      TransistorPoint{"PnpAtTenMilliamperes", "pnp", -1.0, 3795.0, 138.0, 0.03, 0.725}),
    [](const auto& tested) { return tested.param.name; });

class TransistorCircuitTests : public CircuitRun {};

TEST_F(TransistorCircuitTests, SaturatedNpnConnectsItsLoadToGround)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}},
                                  {"R1", "resistor", {1, 2}, {{"resistance", 220.0}}},
                                  {"R2", "resistor", {1, 3}, {{"resistance", 1e4}}},
                                  {"Q1", "npn", {2, 3, 0}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, runSeconds));

    EXPECT_GT(valueAt(voltage(2), settled), 0.0);
    EXPECT_LT(valueAt(voltage(2), settled), 0.3);
}

TEST_F(TransistorCircuitTests, SaturatedPnpConnectsItsLoadToTheSupply)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}},
                                  {"R1", "resistor", {2, 0}, {{"resistance", 220.0}}},
                                  {"R2", "resistor", {3, 0}, {{"resistance", 1e4}}},
                                  {"Q1", "pnp", {2, 3, 1}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, runSeconds));

    EXPECT_LT(valueAt(voltage(1), settled) - valueAt(voltage(2), settled), 0.3);
}

TEST_F(TransistorCircuitTests, CommonEmitterStageAmplifiesByTheRatioOfItsResistors)
{
    constexpr double input = 0.05;
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}, {{"voltage", 9.0}}},
                                  {"R1", "resistor", {1, 3}, {{"resistance", 47e3}}},
                                  {"R2", "resistor", {3, 0}, {{"resistance", 10e3}}},
                                  {"R3", "resistor", {1, 2}, {{"resistance", 2200.0}}},
                                  {"R4", "resistor", {4, 0}, {{"resistance", 470.0}}},
                                  {"Q1", "npn", {2, 3, 4}},
                                  {"V2", "ac_source", {5, 0}, {{"amplitude", input}, {"frequency", 1000.0}}},
                                  {"C1", "capacitor", {5, 3}, {{"capacitance", 1e-5}}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.62));

    const double gain = amplitudeAfter(voltage(2), 0.61) / input;
    EXPECT_GT(gain, 4.4);
    EXPECT_LT(gain, 4.7);
}

TEST_F(TransistorCircuitTests, AstableStartsByItselfAndKeepsItsFrequency)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}},
                                  {"R1", "resistor", {1, 2}, {{"resistance", 470.0}}},
                                  {"R2", "resistor", {1, 3}, {{"resistance", 47e3}}},
                                  {"R3", "resistor", {1, 4}, {{"resistance", 47e3}}},
                                  {"R4", "resistor", {1, 5}, {{"resistance", 470.0}}},
                                  {"C1", "capacitor", {2, 4}, {{"capacitance", 1e-5}}},
                                  {"C2", "capacitor", {5, 3}, {{"capacitance", 1e-5}}},
                                  {"Q1", "npn", {2, 3, 0}},
                                  {"Q2", "npn", {5, 4, 0}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 3.5));

    const auto rises = risesThrough(after(voltage(2), 1.0), 2.5);
    ASSERT_GE(rises.size(), 3U);
    EXPECT_NEAR(1.0 / (rises[2] - rises[1]), 1.53, 0.077);
}

struct MosfetCase {
    std::string name;
    std::string transistor;
    double sign;
    double threshold;
    double transconductance;
    double onResistance;
};

void PrintTo(const MosfetCase& mosfet, std::ostream* output)
{
    *output << mosfet.name;
}

class MosfetTests : public CircuitRun, public ::testing::WithParamInterface<MosfetCase> {
protected:
    double drainCurrentAt(double gateVolts, const Parameters& parameters = {})
    {
        const double sign = GetParam().sign;
        const std::vector<Part> parts{
            {"V1", "dc_source", {1, 0}, {{"voltage", 10.0 * sign}, {"internal_resistance", 1e-6}}},
            {"V2", "dc_source", {2, 0}, {{"voltage", gateVolts * sign}}},
            {"M1", GetParam().transistor, {1, 2, 0}, parameters}};
        run(parts, runSeconds);
        return HasFatalFailure() ? std::nan("") : std::abs(valueAt(current("V1"), settled));
    }
};

TEST_P(MosfetTests, SaturationCurrentFollowsTheSquareLaw)
{
    constexpr double overdrive = 0.9;
    constexpr double channelLengthEffect = 1.1;

    const double drainCurrent = drainCurrentAt(GetParam().threshold + overdrive, {{"drain_resistance", 1e-6}});

    const double expected = GetParam().transconductance / 2.0 * overdrive * overdrive * channelLengthEffect;
    EXPECT_NEAR(drainCurrent, expected, 0.01 * expected);
}

TEST_P(MosfetTests, GateBelowTheThresholdBlocks)
{
    const double drainCurrent = drainCurrentAt(1.5);

    EXPECT_LT(drainCurrent, 1e-6);
}

TEST_P(MosfetTests, OnResistanceMatchesTheDataSheet)
{
    const double sign = GetParam().sign;
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}, {{"voltage", 10.0 * sign}}},
                                  {"R1", "resistor", {1, 2}, {{"resistance", 48.0}}},
                                  {"V2", "dc_source", {3, 0}, {{"voltage", 10.0 * sign}}},
                                  {"M1", GetParam().transistor, {2, 3, 0}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, runSeconds));

    const double resistance = valueAt(voltage(2), settled) / valueAt(current("R1"), settled);
    EXPECT_NEAR(resistance, GetParam().onResistance, 0.05 * GetParam().onResistance);
}

INSTANTIATE_TEST_SUITE_P(BothTypes, MosfetTests,
                         ::testing::Values(MosfetCase{"NChannel", "nmos", 1.0, 2.1, 0.256, 1.5},
                                           MosfetCase{"PChannel", "pmos", -1.0, 2.0, 0.056, 3.6}),
                         [](const auto& tested) { return tested.param.name; });

class MosfetSwitchTests : public CircuitRun {
protected:
    double loadedOutputWithGateAt(double gateVolts, const std::vector<Part>& output)
    {
        std::vector<Part> parts{{"V1", "dc_source", {1, 0}}, {"V2", "dc_source", {3, 0}, {{"voltage", gateVolts}}}};
        parts.insert(parts.end(), output.begin(), output.end());
        run(parts, runSeconds);
        return HasFatalFailure() ? std::nan("") : valueAt(voltage(2), settled);
    }
};

TEST_F(MosfetSwitchTests, NChannelBlocksWithItsGateLow)
{
    const double drain = loadedOutputWithGateAt(
        0.0, {{"R1", "resistor", {1, 2}, {{"resistance", 220.0}}}, {"M1", "nmos", {2, 3, 0}}});

    EXPECT_GT(drain, 4.9);
}

TEST_F(MosfetSwitchTests, NChannelConductsWithItsGateHigh)
{
    const double drain = loadedOutputWithGateAt(
        5.0, {{"R1", "resistor", {1, 2}, {{"resistance", 220.0}}}, {"M1", "nmos", {2, 3, 0}}});

    EXPECT_LT(drain, 0.1);
}

TEST_F(MosfetSwitchTests, PChannelFeedsItsLoadWithItsGateLow)
{
    const double load = loadedOutputWithGateAt(
        0.0, {{"R1", "resistor", {2, 0}, {{"resistance", 220.0}}}, {"M1", "pmos", {2, 3, 1}}});

    EXPECT_GT(load, 4.8);
}

TEST_F(MosfetSwitchTests, PChannelBlocksWithItsGateHigh)
{
    const double load = loadedOutputWithGateAt(
        5.0, {{"R1", "resistor", {2, 0}, {{"resistance", 220.0}}}, {"M1", "pmos", {2, 3, 1}}});

    EXPECT_LT(load, 0.1);
}

TEST_F(MosfetSwitchTests, BodyDiodeConductsFromSourceToDrain)
{
    const std::vector<Part> parts{
        {"V1", "dc_source", {1, 0}}, {"R1", "resistor", {1, 2}}, {"M1", "nmos", {0, 2, 2}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, runSeconds));

    EXPECT_GT(valueAt(voltage(2), settled), 0.6);
    EXPECT_LT(valueAt(voltage(2), settled), 0.8);
}

struct LedPoint {
    std::string component;
    double current;
    double voltage;
};

void PrintTo(const LedPoint& point, std::ostream* output)
{
    *output << point.component;
}

class ColoredLedTests : public CircuitRun, public ::testing::WithParamInterface<LedPoint> {};

TEST_P(ColoredLedTests, ForwardVoltageMatchesTheDataSheet)
{
    constexpr double supply = 12.0;
    const double resistance = (supply - GetParam().voltage) / GetParam().current;
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}, {{"voltage", supply}}},
                                  {"R1", "resistor", {1, 2}, {{"resistance", resistance}}},
                                  {"D1", GetParam().component, {2, 0}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, runSeconds));

    EXPECT_NEAR(valueAt(current("D1"), settled), GetParam().current, 0.02 * GetParam().current);
    EXPECT_NEAR(valueAt(voltage(2), settled), GetParam().voltage, 0.02 * GetParam().voltage);
}

INSTANTIATE_TEST_SUITE_P(EveryColor, ColoredLedTests,
                         ::testing::Values(LedPoint{"led_red", 0.02, 1.85}, LedPoint{"led_yellow", 0.01, 1.95},
                                           LedPoint{"led_green", 0.02, 3.3}, LedPoint{"led_blue", 0.02, 3.3},
                                           LedPoint{"led_white", 0.02, 3.3}),
                         [](const auto& tested) {
                             auto name = tested.param.component;
                             std::erase(name, '_');
                             return name;
                         });

TEST_F(DiodeTests, BlueLedIsDimWhereARedOneIsBright)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}, {{"voltage", 3.3}}},
                                  {"R1", "resistor", {1, 2}, {{"resistance", 100.0}}},
                                  {"D1", "led_red", {2, 0}},
                                  {"R2", "resistor", {1, 3}, {{"resistance", 100.0}}},
                                  {"D2", "led_blue", {3, 0}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, runSeconds));

    EXPECT_GT(valueAt(current("D1"), settled), 3.0 * valueAt(current("D2"), settled));
}

class BreakdownTests : public CircuitRun {
protected:
    double baseVoltageOf(const std::string& transistor, double source)
    {
        const std::vector<Part> parts{{"V1", "dc_source", {1, 0}, {{"voltage", source}}},
                                      {"R1", "resistor", {1, 2}},
                                      {"Q1", transistor, {0, 2, 0}}};
        run(parts, runSeconds);
        return HasFatalFailure() ? std::nan("") : valueAt(voltage(2), settled);
    }
};

TEST_F(BreakdownTests, CoilWithoutADiodeReachesTheBreakdownOfItsMosfet)
{
    const std::vector<Part> parts{
        {"V1", "dc_source", {1, 0}, {{"voltage", 12.0}}},
        {"L1", "inductor", {1, 2}, {{"inductance", 0.1}, {"series_resistance", 100.0}}},
        {"V2", "pulse_source", {3, 0}, {{"high_voltage", 10.0}, {"high_time", 0.01}, {"low_time", 0.01}}},
        {"M1", "nmos", {2, 3, 0}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.05));

    EXPECT_GT(highest(voltage(2)), 65.0);
    EXPECT_LT(highest(voltage(2)), 75.0);
}

TEST_F(BreakdownTests, ReversedBaseOfAnNpnHoldsItsBreakdownVoltage)
{
    const double base = baseVoltageOf("npn", -12.0);

    EXPECT_LT(base, -6.0);
    EXPECT_GT(base, -7.0);
}

TEST_F(BreakdownTests, ReversedBaseOfAPnpHoldsItsBreakdownVoltage)
{
    const double base = baseVoltageOf("pnp", 12.0);

    EXPECT_GT(base, 5.0);
    EXPECT_LT(base, 6.0);
}

}
