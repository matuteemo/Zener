#include "ProbeFixture.hpp"

#include <zener/schematic/Connectivity.hpp>
#include <zener/schematic/InvalidCircuit.hpp>
#include <zener/schematic/NetlistCompiler.hpp>
#include <zener/schematic/UnknownElement.hpp>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <functional>
#include <ostream>
#include <string>

namespace {

using namespace zener::schematic::samples;

using ::testing::HasSubstr;
using zener::contracts::ComponentPin;
using zener::contracts::Point;
using zener::contracts::SetProbeLabel;
using zener::schematic::compileNetlist;
using zener::schematic::findNets;
using zener::schematic::InvalidCircuit;
using zener::schematic::UnknownElement;

std::string rejectionOf(const std::function<void()>& action)
{
    try {
        action();
    } catch (const InvalidCircuit& error) {
        return error.what();
    }
    return "accepted";
}

class ProbeTests : public ProbeFixture {};

struct InvalidProbe {
    std::string name;
    zener::contracts::PlaceProbe placement;
    std::string culprit;
};

std::ostream& operator<<(std::ostream& stream, const InvalidProbe& invalid)
{
    return stream << invalid.name;
}

class InvalidProbeTests : public ProbeFixture, public ::testing::WithParamInterface<InvalidProbe> {};

TEST_P(InvalidProbeTests, PlaceIsRejectedWithoutChangingTheCircuit)
{
    schematic.place(placement(unmeasuredId, "Q1", "resistor", {.x = 0, .y = 10 * step}));
    schematic.place(voltageProbe(firstProbeId, "TP1", {}));
    const auto before = schematic.circuit();

    const auto message = rejectionOf([&] { schematic.place(GetParam().placement); });

    EXPECT_THAT(message, HasSubstr(GetParam().culprit));
    EXPECT_EQ(schematic.circuit(), before);
}

INSTANTIATE_TEST_SUITE_P(
    EveryRule, InvalidProbeTests,
    ::testing::Values(
        InvalidProbe{"BothPlaces",
                     {.id = uuid(secondProbeId),
                      .reference = "TP2",
                      .position = Point{},
                      .target = ComponentPin{.component_id = uuid(resistorId), .pin = "1"}},
                     "either a position or a target"},
        InvalidProbe{"NoPlace", {.id = uuid(secondProbeId), .reference = "TP2"}, "either a position or a target"},
        InvalidProbe{"UnmeasuredCurrent", currentProbe(secondProbeId, "TP2", unmeasuredId, "1"), "Q1"},
        InvalidProbe{"UnknownPin", currentProbe(secondProbeId, "TP2", resistorId, "3"), "'3'"},
        InvalidProbe{"RepeatedUuid", voltageProbe(resistorId, "TP2", {}), "identifier"},
        InvalidProbe{"RepeatedReference", voltageProbe(secondProbeId, "tp1", {}), "'tp1'"},
        InvalidProbe{"InvalidReference", voltageProbe(secondProbeId, "T P", {}), "'T P'"}),
    [](const auto& test) { return test.param.name; });

TEST_F(ProbeTests, PlaceVoltageProbeOnNothingIsAccepted)
{
    schematic.place(voltageProbe(firstProbeId, "TP1", {.x = 20 * step, .y = 20 * step}));

    ASSERT_EQ(probes().size(), 1U);
    EXPECT_EQ(probes()[0].position, (Point{.x = 20 * step, .y = 20 * step}));
    EXPECT_FALSE(probes()[0].label.has_value());
}

TEST_F(ProbeTests, PlaceWithTheReferenceOfAComponentIsAccepted)
{
    schematic.place(currentProbe(firstProbeId, "R1", resistorId, "2"));

    ASSERT_EQ(probes().size(), 1U);
    EXPECT_EQ(probes()[0].target, (ComponentPin{.component_id = uuid(resistorId), .pin = "2"}));
}

TEST_F(ProbeTests, MoveCurrentProbeToAnotherPinChangesItsTarget)
{
    schematic.place(currentProbe(firstProbeId, "TP1", resistorId, "2"));

    schematic.move({.probe_id = upperCaseUuid(firstProbeId),
                    .target = ComponentPin{.component_id = uuid(resistorId), .pin = "1"}});

    ASSERT_EQ(probes().size(), 1U);
    EXPECT_EQ(probes()[0].target, (ComponentPin{.component_id = uuid(resistorId), .pin = "1"}));
}

TEST_F(ProbeTests, MoveToAnotherKindIsRejected)
{
    schematic.place(voltageProbe(firstProbeId, "TP1", {}));
    const auto before = schematic.circuit();

    EXPECT_THROW(schematic.move({.probe_id = uuid(firstProbeId),
                                 .target = ComponentPin{.component_id = uuid(resistorId), .pin = "1"}}),
                 InvalidCircuit);
    EXPECT_EQ(schematic.circuit(), before);
}

TEST_F(ProbeTests, MoveUnknownProbeIsRejected)
{
    EXPECT_THROW(schematic.move({.probe_id = uuid(firstProbeId), .position = Point{}}), UnknownElement);
}

class ValidLabelTests : public ProbeFixture, public ::testing::WithParamInterface<std::string> {};

TEST_P(ValidLabelTests, ChangeLabelKeepsTheText)
{
    schematic.place(voltageProbe(firstProbeId, "TP1", {}));

    schematic.change({.probe_id = uuid(firstProbeId), .label = GetParam()});

    ASSERT_EQ(probes().size(), 1U);
    EXPECT_EQ(probes()[0].label, GetParam());
}

INSTANTIATE_TEST_SUITE_P(FreeText, ValidLabelTests,
                         ::testing::Values("V_out 1", repeated("a", 40), repeated("ñ", 40)));

TEST_F(ProbeTests, ChangeToAnEmptyLabelRemovesIt)
{
    schematic.place(voltageProbe(firstProbeId, "TP1", {}));
    schematic.change({.probe_id = uuid(firstProbeId), .label = "V_out"});

    schematic.change({.probe_id = uuid(firstProbeId), .label = ""});

    ASSERT_EQ(probes().size(), 1U);
    EXPECT_FALSE(probes()[0].label.has_value());
}

class InvalidLabelTests : public ProbeFixture, public ::testing::WithParamInterface<std::string> {};

TEST_P(InvalidLabelTests, ChangeLabelIsRejectedWithoutChangingTheCircuit)
{
    schematic.place(voltageProbe(firstProbeId, "TP1", {}));
    schematic.place(voltageProbe(secondProbeId, "TP2", {}));
    schematic.place(voltageProbe(thirdProbeId, "TP3", {}));
    schematic.change({.probe_id = uuid(secondProbeId), .label = "output"});
    const auto before = schematic.circuit();

    EXPECT_THROW(schematic.change(SetProbeLabel{.probe_id = uuid(firstProbeId), .label = GetParam()}),
                 InvalidCircuit);
    EXPECT_EQ(schematic.circuit(), before);
}

INSTANTIATE_TEST_SUITE_P(EveryRule, InvalidLabelTests,
                         ::testing::Values("   ", "two\nlines", repeated("a", 41), "Output", "tp3"));

TEST_F(ProbeTests, NetsProbeOnASegmentHasTheNetOfTheWire)
{
    schematic.add(wire(wireId, {{.x = 2 * step, .y = 0}, {.x = 6 * step, .y = 0}}));
    schematic.place(voltageProbe(firstProbeId, "TP1", {.x = 4 * step, .y = 0}));

    const auto nets = findNets(schematic.circuit());

    ASSERT_EQ(nets.probes.size(), 1U);
    EXPECT_EQ(nets.probes[0], nets.wires[0]);
}

TEST_F(ProbeTests, NetsProbeOnACrossingHasTheNetOfTheFirstWire)
{
    schematic.add(wire(wireId, {{.x = 0, .y = 4 * step}, {.x = 8 * step, .y = 4 * step}}));
    schematic.add(wire(otherWireId, {{.x = 4 * step, .y = 2 * step}, {.x = 4 * step, .y = 8 * step}}));
    schematic.place(voltageProbe(firstProbeId, "TP1", {.x = 4 * step, .y = 4 * step}));

    const auto nets = findNets(schematic.circuit());

    ASSERT_EQ(nets.probes.size(), 1U);
    EXPECT_EQ(nets.probes[0], nets.wires[0]);
    EXPECT_NE(nets.wires[0], nets.wires[1]);
}

TEST_F(ProbeTests, NetsProbeWithoutAPlaceOnTheCircuitHasNone)
{
    schematic.place(voltageProbe(firstProbeId, "TP1", {.x = 20 * step, .y = 20 * step}));
    schematic.place(currentProbe(secondProbeId, "TP2", resistorId, "1"));

    const auto nets = findNets(schematic.circuit());

    ASSERT_EQ(nets.probes.size(), 2U);
    EXPECT_FALSE(nets.probes[0].has_value());
    EXPECT_FALSE(nets.probes[1].has_value());
}

TEST_F(ProbeTests, CompileCircuitWithProbesGivesTheSameNetlist)
{
    closeTheCircuit();
    const auto before = compileNetlist(schematic.circuit(), resolver);

    schematic.place(voltageProbe(firstProbeId, "A1", {.x = 2 * step, .y = 0}));
    schematic.place(currentProbe(secondProbeId, "A2", resistorId, "1"));

    ASSERT_EQ(probes().size(), 2U);
    EXPECT_EQ(compileNetlist(schematic.circuit(), resolver), before);
}

TEST_F(ProbeTests, CompileUnconnectedPinWithAProbeIsRejected)
{
    schematic.place(placement(groundId, "GND1", "ground", {.x = -2 * step, .y = 0}));
    schematic.place(voltageProbe(firstProbeId, "TP1", {.x = 2 * step, .y = 0}));

    const auto message = rejectionOf([&] { compileNetlist(schematic.circuit(), resolver); });

    ASSERT_EQ(probes().size(), 1U);
    EXPECT_THAT(message, HasSubstr("the pin '2' of R1"));
}

}
