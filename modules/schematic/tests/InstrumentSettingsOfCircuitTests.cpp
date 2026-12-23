#include "SampleCircuits.hpp"

#include <zener/schematic/Schematic.hpp>
#include <zener/schematic/UnknownElement.hpp>

#include <gtest/gtest.h>

namespace {

using zener::contracts::ChannelSource;
using zener::contracts::ConfigureMultimeter;
using zener::contracts::ConfigureOscilloscope;
using zener::contracts::DeleteElements;
using zener::contracts::MoveElements;
using zener::contracts::MultimeterSettings;
using zener::contracts::OscilloscopeSettings;
using zener::schematic::Schematic;
using zener::schematic::UnknownElement;
using zener::schematic::samples::FakeResolver;
using zener::schematic::samples::placement;
using zener::schematic::samples::upperCaseUuid;
using zener::schematic::samples::uuid;

constexpr int probe = 1;
constexpr int resistor = 2;
constexpr int absent = 9;

OscilloscopeSettings observingTheResistor()
{
    OscilloscopeSettings settings{
        .trigger = {.channel = 1, .slope = "rising", .mode = "automatic"}, .vertical_divisions = 8, .sample_rate = 50e3};
    settings.channel_1.source = ChannelSource{.component_id = uuid(resistor), .pin = "1"};
    settings.channel_2.volts_per_division = 2.0;
    return settings;
}

class InstrumentSettingsOfCircuitTests : public ::testing::Test {
protected:
    void SetUp() override
    {
        schematic.place(placement(probe, "XP1", "probe"));
        schematic.place(placement(resistor, "R1", "resistor", {.x = 0, .y = 1000}));
    }

    const FakeResolver resolver;
    Schematic schematic{resolver};
};

TEST_F(InstrumentSettingsOfCircuitTests, MovedInstrumentKeepsItsSettings)
{
    schematic.configure(ConfigureOscilloscope{.component_id = upperCaseUuid(probe), .settings = observingTheResistor()});

    schematic.move(MoveElements{.element_ids = {uuid(probe)}, .offset = {.x = 100, .y = 0}});

    EXPECT_EQ(schematic.circuit().components.at(0).oscilloscope, observingTheResistor());
}

TEST_F(InstrumentSettingsOfCircuitTests, DeletedSourceReturnsTheChannelToItsPin)
{
    schematic.configure(ConfigureOscilloscope{.component_id = uuid(probe), .settings = observingTheResistor()});

    schematic.remove(DeleteElements{.element_ids = {uuid(resistor)}});

    const auto& settings = schematic.circuit().components.at(0).oscilloscope;
    ASSERT_TRUE(settings.has_value());
    EXPECT_FALSE(settings->channel_1.source.has_value());
    EXPECT_DOUBLE_EQ(settings->channel_2.volts_per_division, 2.0);
}

TEST_F(InstrumentSettingsOfCircuitTests, DeletedSourceReturnsTheMultimeterToItsPin)
{
    const MultimeterSettings settings{
        .function = "current", .sample_rate = 50e3, .source = ChannelSource{.component_id = uuid(resistor)}};
    schematic.configure(ConfigureMultimeter{.component_id = uuid(probe), .settings = settings});

    schematic.remove(DeleteElements{.element_ids = {uuid(resistor)}});

    const auto& kept = schematic.circuit().components.at(0).multimeter;
    ASSERT_TRUE(kept.has_value());
    EXPECT_EQ(kept->function, "current");
    EXPECT_FALSE(kept->source.has_value());
}

TEST_F(InstrumentSettingsOfCircuitTests, UnknownInstrumentIsRejected)
{
    const ConfigureOscilloscope unknown{.component_id = uuid(absent), .settings = observingTheResistor()};

    EXPECT_THROW(schematic.configure(unknown), UnknownElement);
}

}
