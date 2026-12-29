#include "ProbeFixture.hpp"

#include <zener/schematic/InvalidCircuit.hpp>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <ostream>
#include <string>

namespace {

using ::testing::HasSubstr;
using ::testing::ThrowsMessage;
using zener::contracts::Circuit;
using zener::contracts::ConfigureMultimeter;
using zener::contracts::ConfigureOscilloscope;
using zener::contracts::Point;
using zener::contracts::SetParameters;
using zener::contracts::SetProbeLabel;
using zener::schematic::InvalidCircuit;
using zener::schematic::Schematic;

namespace samples = zener::schematic::samples;

constexpr int instrumentId = samples::unmeasuredId;

class RestoredCircuitTests : public samples::ProbeFixture {
protected:
    void SetUp() override
    {
        ProbeFixture::SetUp();
        closeTheCircuit();
        schematic.place(samples::voltageProbe(samples::firstProbeId, "TP1", {.x = -2 * samples::step, .y = 0}));
        schematic.place(samples::currentProbe(samples::secondProbeId, "TP2", samples::resistorId, "1"));
        restored.place(samples::placement(samples::resistorId, "R9", "resistor"));
    }

    void placeConfiguredInstrument()
    {
        auto placed = samples::placement(instrumentId, "XP1", "probe", {.x = 0, .y = 10 * samples::step});
        placed.rotation = 90;
        schematic.place(placed);
        ConfigureOscilloscope oscilloscope{
            .component_id = samples::uuid(instrumentId),
            .settings = {.trigger = {.channel = 1, .slope = "rising", .mode = "automatic"}, .vertical_divisions = 8}};
        oscilloscope.settings.channel_1.probe_id = samples::uuid(samples::firstProbeId);
        schematic.configure(oscilloscope);
        schematic.configure(ConfigureMultimeter{.component_id = samples::uuid(instrumentId),
                                                .settings = {.function = "current", .sample_rate = 50e3}});
    }

    Schematic restored{resolver};
};

TEST_F(RestoredCircuitTests, RestoreCompleteCircuitReplacesTheContentWithAnEqualOne)
{
    placeConfiguredInstrument();
    schematic.change(SetParameters{.component_id = samples::uuid(samples::resistorId),
                                   .parameters = {{"resistance", 220.0}},
                                   .reference_offset = Point{.x = samples::step, .y = -samples::step}});
    schematic.change(SetProbeLabel{.probe_id = samples::uuid(samples::firstProbeId), .label = "V_out 1"});

    restored.restore(schematic.circuit());

    EXPECT_EQ(restored.circuit(), schematic.circuit());
}

TEST_F(RestoredCircuitTests, RestoreProbesThatExchangedTheirNamesGivesAnEqualCircuit)
{
    schematic.change(SetProbeLabel{.probe_id = samples::uuid(samples::firstProbeId), .label = "other"});
    schematic.change(SetProbeLabel{.probe_id = samples::uuid(samples::secondProbeId), .label = "TP1"});
    schematic.change(SetProbeLabel{.probe_id = samples::uuid(samples::firstProbeId), .label = "TP2"});

    restored.restore(schematic.circuit());

    EXPECT_EQ(restored.circuit(), schematic.circuit());
}

TEST_F(RestoredCircuitTests, RestoreComponentWithoutAParameterGivesItsDefault)
{
    auto saved = schematic.circuit();
    saved.components.front().parameters.erase("resistance");

    restored.restore(saved);

    EXPECT_EQ(restored.circuit(), schematic.circuit());
}

struct BrokenCircuit {
    std::string name;
    void (*damage)(Circuit&);
    std::string cause;
};

std::ostream& operator<<(std::ostream& stream, const BrokenCircuit& broken)
{
    return stream << broken.name;
}

class BrokenCircuitTests : public RestoredCircuitTests, public ::testing::WithParamInterface<BrokenCircuit> {};

TEST_P(BrokenCircuitTests, RestoreIsRejectedWithItsCauseAndWithoutChanges)
{
    auto saved = schematic.circuit();
    GetParam().damage(saved);
    const auto before = restored.circuit();

    EXPECT_THAT([&] { restored.restore(saved); }, ThrowsMessage<InvalidCircuit>(HasSubstr(GetParam().cause)));

    EXPECT_EQ(restored.circuit(), before);
}

INSTANTIATE_TEST_SUITE_P(
    EveryCause, BrokenCircuitTests,
    ::testing::Values(
        BrokenCircuit{"RepeatedUuid", [](auto& saved) { saved.wires.back().id = saved.wires.front().id; },
                      samples::uuid(samples::wireId)},
        BrokenCircuit{"RepeatedReference", [](auto& saved) { saved.components.back().reference = "R1"; }, "R1"},
        BrokenCircuit{"DiagonalWire", [](auto& saved) { saved.wires.back().points.back().x += 1; }, "wire"},
        BrokenCircuit{"UnknownParameter",
                      [](auto& saved) { saved.components.front().parameters["power"] = 1.0; }, "power"},
        BrokenCircuit{"UnknownComponent", [](auto& saved) { saved.components.front().library_id = "capacitor"; },
                      "capacitor"},
        BrokenCircuit{"PinInAnotherPlace",
                      [](auto& saved) { saved.components.front().pins.front().position.x += 1; }, "R1"}),
    [](const auto& test) { return test.param.name; });

}
