#include <zener/library/ComponentLibrary.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

namespace {

using zener::contracts::Pin;
using zener::library::ComponentLibrary;

struct ShippedComponent {
    std::string id;
    std::vector<Pin> pins;
};

std::ostream& operator<<(std::ostream& stream, const ShippedComponent& component)
{
    return stream << component.id;
}

class ShippedComponentLibraryTests : public ::testing::TestWithParam<ShippedComponent> {
protected:
    const ComponentLibrary library{ZENER_COMPONENTS_DIR};
};

TEST_P(ShippedComponentLibraryTests, ComponentHasItsAgreedPins)
{
    const auto& expected = GetParam();

    const auto descriptor = library.resolve(expected.id);

    ASSERT_TRUE(descriptor.has_value());
    EXPECT_EQ(descriptor->pins, expected.pins);
}

TEST_P(ShippedComponentLibraryTests, EveryPinIsOnTheGrid)
{
    constexpr std::int64_t gridPitch = 2540000;

    const auto descriptor = library.resolve(GetParam().id);

    ASSERT_TRUE(descriptor.has_value());
    for (const auto& pin : descriptor->pins) {
        EXPECT_EQ(pin.position.x % gridPitch, 0) << pin.name;
        EXPECT_EQ(pin.position.y % gridPitch, 0) << pin.name;
    }
}

TEST_P(ShippedComponentLibraryTests, OnlyTwoPinComponentsDeclareMeasuredCurrent)
{
    const auto& expected = GetParam();

    const auto descriptor = library.resolve(expected.id);

    ASSERT_TRUE(descriptor.has_value());
    EXPECT_EQ(descriptor->current.has_value(), expected.pins.size() == 2);
}

INSTANTIATE_TEST_SUITE_P(
    BaseComponents, ShippedComponentLibraryTests,
    ::testing::Values(
        ShippedComponent{"resistor", {{"1", {-5080000, 0}}, {"2", {5080000, 0}}}},
        ShippedComponent{"switch", {{"1", {-5080000, 0}}, {"2", {5080000, 0}}}},
        ShippedComponent{"led", {{"anode", {-5080000, 0}}, {"cathode", {5080000, 0}}}},
        ShippedComponent{"dc_source", {{"positive", {0, -5080000}}, {"negative", {0, 5080000}}}},
        ShippedComponent{"ground", {{"gnd", {0, 0}}}}));

INSTANTIATE_TEST_SUITE_P(
    CompleteLibrary, ShippedComponentLibraryTests,
    ::testing::Values(
        ShippedComponent{"ac_source", {{"positive", {0, -5080000}}, {"negative", {0, 5080000}}}},
        ShippedComponent{"pulse_source", {{"positive", {0, -5080000}}, {"negative", {0, 5080000}}}},
        ShippedComponent{"capacitor", {{"1", {-5080000, 0}}, {"2", {5080000, 0}}}},
        ShippedComponent{"inductor", {{"1", {-5080000, 0}}, {"2", {5080000, 0}}}},
        ShippedComponent{"potentiometer", {{"1", {-5080000, 0}}, {"wiper", {0, -5080000}}, {"2", {5080000, 0}}}},
        ShippedComponent{"push_button", {{"1", {-5080000, 0}}, {"2", {5080000, 0}}}},
        ShippedComponent{"diode", {{"anode", {-5080000, 0}}, {"cathode", {5080000, 0}}}},
        ShippedComponent{"npn",
                         {{"collector", {2540000, -5080000}}, {"base", {-5080000, 0}}, {"emitter", {2540000, 5080000}}}},
        ShippedComponent{"pnp",
                         {{"collector", {2540000, 5080000}}, {"base", {-5080000, 0}}, {"emitter", {2540000, -5080000}}}},
        ShippedComponent{"nmos",
                         {{"drain", {2540000, -5080000}}, {"gate", {-5080000, 0}}, {"source", {2540000, 5080000}}}},
        ShippedComponent{"pmos",
                         {{"drain", {2540000, 5080000}}, {"gate", {-5080000, 0}}, {"source", {2540000, -5080000}}}},
        ShippedComponent{"op_amp",
                         {{"non_inverting", {-7620000, 2540000}},
                          {"inverting", {-7620000, -2540000}},
                          {"output", {7620000, 0}},
                          {"positive_supply", {0, -7620000}},
                          {"negative_supply", {0, 7620000}}}}),
    [](const auto& tested) {
        auto name = tested.param.id;
        std::erase(name, '_');
        return name;
    });

class DefaultsOfShippedComponentLibraryTests : public ::testing::Test {
protected:
    const ComponentLibrary library{ZENER_COMPONENTS_DIR};
};

TEST_F(DefaultsOfShippedComponentLibraryTests, SourceGivesFiveVolts)
{
    const auto source = library.resolve("dc_source");

    ASSERT_TRUE(source.has_value());
    EXPECT_DOUBLE_EQ(source->parameters.at("voltage"), 5.0);
}

TEST_F(DefaultsOfShippedComponentLibraryTests, ResistorHasOneKiloohm)
{
    const auto resistor = library.resolve("resistor");

    ASSERT_TRUE(resistor.has_value());
    EXPECT_DOUBLE_EQ(resistor->parameters.at("resistance"), 1000.0);
}

TEST_F(DefaultsOfShippedComponentLibraryTests, SwitchDeclaresItsControl)
{
    const auto component = library.resolve("switch");

    ASSERT_TRUE(component.has_value());
    EXPECT_TRUE(component->control.has_value());
}

TEST_F(DefaultsOfShippedComponentLibraryTests, LedReachesFullBrightnessAtTwentyMilliamperes)
{
    const auto led = library.resolve("led");

    ASSERT_TRUE(led.has_value());
    ASSERT_TRUE(led->light.has_value());
    EXPECT_DOUBLE_EQ(led->light->nominal_current, 0.02);
}

struct ShippedParameter {
    std::string component;
    std::string name;
    double defaultValue;
};

std::ostream& operator<<(std::ostream& stream, const ShippedParameter& parameter)
{
    return stream << parameter.component << ' ' << parameter.name;
}

class PositiveParameterOfShippedLibraryTests : public ::testing::TestWithParam<ShippedParameter> {
protected:
    const ComponentLibrary library{ZENER_COMPONENTS_DIR};
};

TEST_P(PositiveParameterOfShippedLibraryTests, ParameterHasItsDefaultAndMustBeAboveZero)
{
    const auto descriptor = library.resolve(GetParam().component);

    ASSERT_TRUE(descriptor.has_value());
    ASSERT_TRUE(descriptor->parameters.contains(GetParam().name));
    EXPECT_DOUBLE_EQ(descriptor->parameters.at(GetParam().name), GetParam().defaultValue);
    ASSERT_TRUE(descriptor->positive.has_value());
    EXPECT_EQ(std::ranges::count(*descriptor->positive, GetParam().name), 1);
}

INSTANTIATE_TEST_SUITE_P(RealComponents, PositiveParameterOfShippedLibraryTests,
                         ::testing::Values(ShippedParameter{"dc_source", "internal_resistance", 0.1},
                                           ShippedParameter{"resistor", "resistance", 1000.0},
                                           ShippedParameter{"switch", "closed_resistance", 1.0},
                                           ShippedParameter{"led", "saturation_current", 1e-20},
                                           ShippedParameter{"led", "emission_coefficient", 2.0},
                                           ShippedParameter{"led", "series_resistance", 2.0},
                                           ShippedParameter{"led", "nominal_current", 0.02}),
                         [](const auto& tested) {
                             auto name = tested.param.component + tested.param.name;
                             std::erase(name, '_');
                             return name;
                         });

INSTANTIATE_TEST_SUITE_P(CompleteLibrary, PositiveParameterOfShippedLibraryTests,
                         ::testing::Values(ShippedParameter{"ac_source", "frequency", 1.0},
                                           ShippedParameter{"ac_source", "internal_resistance", 0.1},
                                           ShippedParameter{"pulse_source", "high_time", 0.5},
                                           ShippedParameter{"pulse_source", "low_time", 0.5},
                                           ShippedParameter{"pulse_source", "internal_resistance", 0.1},
                                           ShippedParameter{"capacitor", "capacitance", 1e-6},
                                           ShippedParameter{"capacitor", "leakage_resistance", 1e8},
                                           ShippedParameter{"inductor", "inductance", 1e-3},
                                           ShippedParameter{"inductor", "series_resistance", 1.0},
                                           ShippedParameter{"potentiometer", "resistance", 1e4},
                                           ShippedParameter{"push_button", "closed_resistance", 1.0},
                                           ShippedParameter{"diode", "saturation_current", 4.2e-9},
                                           ShippedParameter{"diode", "emission_coefficient", 1.93},
                                           ShippedParameter{"diode", "series_resistance", 0.64},
                                           ShippedParameter{"diode", "breakdown_voltage", 100.0},
                                           ShippedParameter{"npn", "current_gain", 220.0},
                                           ShippedParameter{"npn", "early_voltage", 120.0},
                                           ShippedParameter{"npn", "knee_current", 0.23},
                                           ShippedParameter{"pnp", "current_gain", 200.0},
                                           ShippedParameter{"pnp", "early_voltage", 31.0},
                                           ShippedParameter{"pnp", "knee_current", 0.11},
                                           ShippedParameter{"pnp", "leakage_current", 3.5e-15},
                                           ShippedParameter{"nmos", "threshold_voltage", 2.1},
                                           ShippedParameter{"nmos", "transconductance", 0.256},
                                           ShippedParameter{"nmos", "drain_resistance", 1.0},
                                           ShippedParameter{"pmos", "threshold_voltage", 2.0},
                                           ShippedParameter{"pmos", "transconductance", 0.056},
                                           ShippedParameter{"pmos", "drain_resistance", 1.3},
                                           ShippedParameter{"op_amp", "gain", 1e5},
                                           ShippedParameter{"op_amp", "bandwidth", 7e5},
                                           ShippedParameter{"op_amp", "slew_rate", 3e5},
                                           ShippedParameter{"op_amp", "input_resistance", 1e9},
                                           ShippedParameter{"op_amp", "output_resistance", 40.0}),
                         [](const auto& tested) {
                             auto name = tested.param.component + tested.param.name;
                             std::erase(name, '_');
                             return name;
                         });

TEST_F(DefaultsOfShippedComponentLibraryTests, OnlyThePotentiometerDeclaresAWiper)
{
    const auto potentiometer = library.resolve("potentiometer");
    const auto pushButton = library.resolve("push_button");

    ASSERT_TRUE(potentiometer.has_value());
    ASSERT_TRUE(pushButton.has_value());
    EXPECT_TRUE(potentiometer->wiper.has_value());
    EXPECT_FALSE(pushButton->wiper.has_value());
    EXPECT_TRUE(pushButton->control.has_value());
}

TEST_F(DefaultsOfShippedComponentLibraryTests, OpAmpHasTheOffsetOfAnLm358)
{
    const auto amplifier = library.resolve("op_amp");

    ASSERT_TRUE(amplifier.has_value());
    EXPECT_DOUBLE_EQ(amplifier->parameters.at("input_offset_voltage"), 3e-3);
}

INSTANTIATE_TEST_SUITE_P(
    Instruments, ShippedComponentLibraryTests,
    ::testing::Values(ShippedComponent{"oscilloscope",
                                       {{"channel_1", {-7620000, -2540000}},
                                        {"channel_2", {-7620000, 2540000}},
                                        {"reference", {0, 7620000}}}},
                      ShippedComponent{"multimeter",
                                       {{"ampere", {-5080000, 7620000}},
                                        {"common", {0, 7620000}},
                                        {"volt_ohm", {5080000, 7620000}}}}),
    [](const auto& tested) { return tested.param.id; });

INSTANTIATE_TEST_SUITE_P(Instruments, PositiveParameterOfShippedLibraryTests,
                         ::testing::Values(ShippedParameter{"oscilloscope", "input_resistance", 1e7},
                                           ShippedParameter{"multimeter", "input_resistance", 1e7},
                                           ShippedParameter{"multimeter", "shunt_resistance", 0.01}),
                         [](const auto& tested) {
                             auto name = tested.param.component + tested.param.name;
                             std::erase(name, '_');
                             return name;
                         });

TEST_F(DefaultsOfShippedComponentLibraryTests, InstrumentsDeclareTheirSignals)
{
    const auto oscilloscope = library.resolve("oscilloscope");
    const auto multimeter = library.resolve("multimeter");

    ASSERT_TRUE(oscilloscope && oscilloscope->instrument);
    ASSERT_TRUE(multimeter && multimeter->instrument);
    EXPECT_EQ(oscilloscope->instrument->kind, "oscilloscope");
    EXPECT_EQ(oscilloscope->instrument->voltages.size(), 2U);
    EXPECT_EQ(multimeter->instrument->kind, "multimeter");
    EXPECT_EQ(multimeter->instrument->voltages.size(), 1U);
    EXPECT_EQ(multimeter->instrument->currents.size(), 2U);
    EXPECT_TRUE(multimeter->instrument->test_source.has_value());
}

INSTANTIATE_TEST_SUITE_P(
    RealParts, ShippedComponentLibraryTests,
    ::testing::Values(
        ShippedComponent{"led_red", {{"anode", {-5080000, 0}}, {"cathode", {5080000, 0}}}},
        ShippedComponent{"led_yellow", {{"anode", {-5080000, 0}}, {"cathode", {5080000, 0}}}},
        ShippedComponent{"led_green", {{"anode", {-5080000, 0}}, {"cathode", {5080000, 0}}}},
        ShippedComponent{"led_blue", {{"anode", {-5080000, 0}}, {"cathode", {5080000, 0}}}},
        ShippedComponent{"led_white", {{"anode", {-5080000, 0}}, {"cathode", {5080000, 0}}}},
        ShippedComponent{"instrumentation_amplifier",
                         {{"non_inverting", {-7620000, 5080000}},
                          {"inverting", {-7620000, -5080000}},
                          {"gain_1", {-7620000, -2540000}},
                          {"gain_2", {-7620000, 2540000}},
                          {"output", {7620000, 0}},
                          {"reference", {5080000, 10160000}},
                          {"positive_supply", {0, -10160000}},
                          {"negative_supply", {0, 10160000}}}}),
    [](const auto& tested) {
        auto name = tested.param.id;
        std::erase(name, '_');
        return name;
    });

INSTANTIATE_TEST_SUITE_P(
    RealParts, PositiveParameterOfShippedLibraryTests,
    ::testing::Values(ShippedParameter{"resistor", "power_rating", 0.25},
                      ShippedParameter{"capacitor", "voltage_rating", 25.0},
                      ShippedParameter{"npn", "emitter_base_breakdown", 6.0},
                      ShippedParameter{"pnp", "emitter_base_breakdown", 5.0},
                      ShippedParameter{"nmos", "breakdown_voltage", 70.0},
                      ShippedParameter{"pmos", "breakdown_voltage", 45.0},
                      ShippedParameter{"op_amp", "source_current", 0.04},
                      ShippedParameter{"op_amp", "sink_current", 0.02},
                      ShippedParameter{"instrumentation_amplifier", "gain_bandwidth", 12e6},
                      ShippedParameter{"instrumentation_amplifier", "output_bandwidth", 1e6},
                      ShippedParameter{"instrumentation_amplifier", "slew_rate", 1.2e6},
                      ShippedParameter{"instrumentation_amplifier", "input_resistance", 1e10},
                      ShippedParameter{"instrumentation_amplifier", "output_current", 0.018}),
    [](const auto& tested) {
        auto name = tested.param.component + tested.param.name;
        std::erase(name, '_');
        return name;
    });

INSTANTIATE_TEST_SUITE_P(Supplies, ShippedComponentLibraryTests,
                         ::testing::Values(ShippedComponent{"dc_supply", {{"output", {0, 5080000}}}},
                                           ShippedComponent{"ac_supply", {{"output", {0, 5080000}}}}),
                         [](const auto& tested) {
                             auto name = tested.param.id;
                             std::erase(name, '_');
                             return name;
                         });

struct SupplyOfSource {
    std::string supply;
    std::string source;
};

std::ostream& operator<<(std::ostream& stream, const SupplyOfSource& pair)
{
    return stream << pair.supply;
}

class ShippedSupplyTests : public ::testing::TestWithParam<SupplyOfSource> {
protected:
    const ComponentLibrary library{ZENER_COMPONENTS_DIR};
};

TEST_P(ShippedSupplyTests, SupplyHasTheParametersOfItsSourceAndProvidesTheGround)
{
    const auto supply = library.resolve(GetParam().supply);
    const auto source = library.resolve(GetParam().source);

    ASSERT_TRUE(supply.has_value());
    ASSERT_TRUE(source.has_value());
    EXPECT_EQ(supply->parameters, source->parameters);
    EXPECT_EQ(supply->positive, source->positive);
    EXPECT_EQ(supply->provides_ground, true);
}

INSTANTIATE_TEST_SUITE_P(BothKinds, ShippedSupplyTests,
                         ::testing::Values(SupplyOfSource{"dc_supply", "dc_source"},
                                           SupplyOfSource{"ac_supply", "ac_source"}),
                         [](const auto& tested) {
                             auto name = tested.param.supply;
                             std::erase(name, '_');
                             return name;
                         });

TEST_F(DefaultsOfShippedComponentLibraryTests, OnlyTheGainPinsOfTheInstrumentationAmplifierCanBeOpen)
{
    const auto amplifier = library.resolve("instrumentation_amplifier");

    ASSERT_TRUE(amplifier.has_value());
    ASSERT_TRUE(amplifier->open_pins.has_value());
    EXPECT_EQ(*amplifier->open_pins, (std::vector<std::string>{"gain_1", "gain_2"}));
}

}
