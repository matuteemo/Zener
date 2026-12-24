#include "CircuitRun.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <vector>

namespace {

using zener::contracts::Sample;
using zener::real_components::after;
using zener::real_components::amplitudeAfter;
using zener::real_components::CircuitRun;
using zener::real_components::highest;
using zener::real_components::InputChange;
using zener::real_components::Part;
using zener::real_components::valueAt;

class PassiveCircuitTests : public CircuitRun {};

TEST_F(PassiveCircuitTests, CapacitorChargesFromTheStartOfTheRun)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}},
                                  {"R1", "resistor", {1, 2}, {{"resistance", 1e4}}},
                                  {"C1", "capacitor", {2, 0}, {{"capacitance", 1e-4}}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 1.01));

    EXPECT_NEAR(valueAt(voltage(2), 0.0), 0.0, 0.01);
    EXPECT_NEAR(valueAt(voltage(2), 1.0), 3.1606, 0.0316);
}

TEST_F(PassiveCircuitTests, CapacitorsInSeriesShareTheVoltage)
{
    const std::vector<Part> parts{
        {"V1", "dc_source", {1, 0}}, {"C1", "capacitor", {1, 2}}, {"C2", "capacitor", {2, 0}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.05));

    EXPECT_NEAR(valueAt(voltage(2), 0.04), 2.5, 0.025);
}

TEST_F(PassiveCircuitTests, CurrentOfAnInductorRisesWithItsTimeConstant)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}, {{"internal_resistance", 1e-3}}},
                                  {"L1", "inductor", {1, 2}, {{"inductance", 1.0}, {"series_resistance", 1.0}}},
                                  {"R1", "resistor", {2, 0}, {{"resistance", 99.0}}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.02));

    EXPECT_NEAR(valueAt(current("L1"), 0.01), 31.6e-3, 0.316e-3);
}

TEST_F(PassiveCircuitTests, CoilSwitchedOffSettlesWithoutAFalseOscillation)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}},
                                  {"S1", "switch", {1, 2}},
                                  {"L1", "inductor", {2, 3}, {{"inductance", 0.1}}},
                                  {"R1", "resistor", {3, 0}, {{"resistance", 100.0}}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.1, {{0.02, "VS1_control", 1.0}, {0.05, "VS1_control", 0.0}}));

    const auto& coil = voltage(2);
    const double cut = std::ranges::min_element(coil, {}, &Sample::value)->time;
    EXPECT_GT(cut, 0.05);
    EXPECT_LT(highest(after(coil, cut + 1e-3)), 1e-3);
    EXPECT_GT(zener::real_components::lowest(after(coil, cut + 1e-3)), -1e-3);
}

class ResonanceTests : public CircuitRun, public ::testing::WithParamInterface<double> {
protected:
    static constexpr double inductance = 0.01;
    static constexpr double finalVoltage = 5.0;

    static double capacitance()
    {
        const double angularFrequency = 2.0 * std::numbers::pi * GetParam();
        return 1.0 / (angularFrequency * angularFrequency * inductance);
    }

    double envelopeAt(double time) const
    {
        const double impedance = std::sqrt(inductance / capacitance());
        return std::hypot(valueAt(voltage(3), time) - finalVoltage, impedance * valueAt(current("L1"), time));
    }
};

TEST_P(ResonanceTests, RingingDecaysWithItsTimeConstant)
{
    const std::vector<Part> parts{
        {"V1", "pulse_source", {1, 0}, {{"high_voltage", finalVoltage}, {"high_time", 0.01}, {"low_time", 0.01}}},
        {"R1", "resistor", {1, 2}, {{"resistance", 8.9}}},
        {"L1", "inductor", {2, 3}, {{"inductance", inductance}, {"series_resistance", 1.0}}},
        {"C1", "capacitor", {3, 0}, {{"capacitance", capacitance()}}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.002));

    EXPECT_NEAR(envelopeAt(0.0011) / envelopeAt(0.0001), std::exp(-0.5), 0.05 * std::exp(-0.5));
}

INSTANTIATE_TEST_SUITE_P(AudioFrequencies, ResonanceTests, ::testing::Values(3e3, 1e4, 2e4));

TEST_F(PassiveCircuitTests, FilterAttenuatesASine)
{
    const std::vector<Part> parts{{"V1", "ac_source", {1, 0}, {{"amplitude", 1.0}, {"frequency", 1000.0}}},
                                  {"R1", "resistor", {1, 2}},
                                  {"C1", "capacitor", {2, 0}, {{"capacitance", 1e-7}}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.05));

    EXPECT_NEAR(amplitudeAfter(voltage(2), 0.03), 0.8467, 8.5e-3);
}

TEST_F(PassiveCircuitTests, OffsetMovesTheCenterOfASine)
{
    const std::vector<Part> parts{
        {"V1", "ac_source", {1, 0}, {{"amplitude", 1.0}, {"frequency", 100.0}, {"offset", 3.0}}},
        {"R1", "resistor", {1, 0}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.03));

    EXPECT_NEAR(highest(after(voltage(1), 0.01)), 4.0, 0.04);
    EXPECT_NEAR(zener::real_components::lowest(after(voltage(1), 0.01)), 2.0, 0.02);
}

TEST_F(PassiveCircuitTests, PulseSourceAlternatesFromHighToLow)
{
    const std::vector<Part> parts{{"V1", "pulse_source", {1, 0}}, {"R1", "resistor", {1, 0}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 1.3));

    EXPECT_NEAR(valueAt(voltage(1), 0.25), 5.0, 0.05);
    EXPECT_NEAR(valueAt(voltage(1), 0.75), 0.0, 0.05);
    EXPECT_NEAR(valueAt(voltage(1), 1.25), 5.0, 0.05);
}

TEST_F(PassiveCircuitTests, PushButtonConductsWhileItIsClosed)
{
    const std::vector<Part> parts{
        {"V1", "dc_source", {1, 0}}, {"S1", "push_button", {1, 2}}, {"R1", "resistor", {2, 0}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.08, {{0.02, "VS1_control", 1.0}, {0.05, "VS1_control", 0.0}}));

    EXPECT_NEAR(valueAt(voltage(2), 0.015), 0.0, 0.01);
    EXPECT_NEAR(valueAt(voltage(2), 0.045), 5.0, 0.05);
    EXPECT_NEAR(valueAt(voltage(2), 0.075), 0.0, 0.01);
}

struct WiperCase {
    std::string name;
    double position;
    double volts;
};

void PrintTo(const WiperCase& wiper, std::ostream* output)
{
    *output << wiper.name;
}

class PotentiometerTests : public CircuitRun, public ::testing::WithParamInterface<WiperCase> {};

TEST_P(PotentiometerTests, WiperDividesTheVoltage)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}},
                                  {"RV1", "potentiometer", {1, 2, 0}},
                                  {"R1", "resistor", {2, 0}, {{"resistance", 1e8}}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.05, {{0.005, "VRV1_control", GetParam().position}}));

    EXPECT_NEAR(valueAt(voltage(2), 0.04), GetParam().volts, 0.0375);
}

INSTANTIATE_TEST_SUITE_P(Travel, PotentiometerTests,
                         ::testing::Values(WiperCase{"FirstPin", 0.0, 5.0}, WiperCase{"Quarter", 0.25, 3.75},
                                           WiperCase{"Center", 0.5, 2.5}, WiperCase{"LastPin", 1.0, 0.0}),
                         [](const auto& tested) { return tested.param.name; });

TEST_F(PassiveCircuitTests, WiperJoinedToAnOuterPinReachesBothEnds)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}},
                                  {"RV1", "potentiometer", {1, 2, 2}},
                                  {"R1", "resistor", {2, 3}, {{"resistance", 220.0}}},
                                  {"D1", "led", {3, 0}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.1, {{0.03, "VRV1_control", 1.0}, {0.06, "VRV1_control", 0.0}}));

    EXPECT_NEAR(valueAt(current("D1"), 0.025), 12.75e-3, 0.13e-3);
    EXPECT_NEAR(valueAt(current("D1"), 0.055), 0.297e-3, 0.006e-3);
    EXPECT_NEAR(valueAt(current("D1"), 0.095), 12.75e-3, 0.13e-3);
}

}
