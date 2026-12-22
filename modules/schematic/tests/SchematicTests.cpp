#include "SampleCircuits.hpp"

#include <zener/schematic/InvalidCircuit.hpp>
#include <zener/schematic/Schematic.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <ostream>
#include <string>
#include <vector>

namespace {

using zener::contracts::AddWire;
using zener::contracts::Component;
using zener::contracts::Pin;
using zener::contracts::PlaceComponent;
using zener::contracts::Point;
using zener::contracts::toJson;
using zener::contracts::Wire;
using zener::schematic::InvalidCircuit;
using zener::schematic::Schematic;
using zener::schematic::samples::FakeResolver;
using zener::schematic::samples::pinOffset;
using zener::schematic::samples::placement;
using zener::schematic::samples::upperCaseUuid;
using zener::schematic::samples::uuid;
using zener::schematic::samples::wire;

constexpr auto maximum = std::numeric_limits<std::int64_t>::max();
constexpr auto minimum = std::numeric_limits<std::int64_t>::min();

class SchematicTests : public ::testing::Test {
protected:
    const FakeResolver resolver;
    Schematic schematic{resolver};
};

TEST_F(SchematicTests, PlacedComponentIsReportedWithItsFinalPins)
{
    auto resistor = placement(1, "R1", "resistor", {.x = 2540000, .y = 7620000});
    resistor.parameters = {{"resistance", 220.0}};

    schematic.place(resistor);

    const std::vector<Component> expected{{.id = uuid(1),
                                           .library_id = "resistor",
                                           .reference = "R1",
                                           .position = {.x = 2540000, .y = 7620000},
                                           .rotation = 0,
                                           .parameters = {{"resistance", 220.0}},
                                           .pins = {{.name = "1", .position = {.x = -2540000, .y = 7620000}},
                                                    {.name = "2", .position = {.x = 7620000, .y = 7620000}}}}};
    EXPECT_EQ(schematic.circuit().components, expected);
}

TEST_F(SchematicTests, ParameterThatIsNotGivenKeepsItsDefault)
{
    const auto resistor = placement(1, "R1", "resistor");

    schematic.place(resistor);

    ASSERT_EQ(schematic.circuit().components.size(), 1u);
    EXPECT_DOUBLE_EQ(schematic.circuit().components.front().parameters.at("resistance"), 1000.0);
}

TEST_F(SchematicTests, PinAtTheLimitOfTheCoordinatesIsAccepted)
{
    const auto resistor = placement(1, "R1", "resistor", {.x = maximum - pinOffset, .y = minimum});

    schematic.place(resistor);

    ASSERT_EQ(schematic.circuit().components.size(), 1u);
    EXPECT_EQ(schematic.circuit().components.front().pins.back().position, (Point{.x = maximum, .y = minimum}));
}

TEST_F(SchematicTests, AddedWireIsReportedWithItsPoints)
{
    const std::vector<Point> corner{{.x = 0, .y = 0}, {.x = 10, .y = 0}, {.x = 10, .y = -10}};

    schematic.add(wire(1, corner));

    const std::vector<Wire> expected{{.id = uuid(1), .points = corner}};
    EXPECT_EQ(schematic.circuit().wires, expected);
}

TEST_F(SchematicTests, SameCommandsGiveIdenticalSerializedCircuits)
{
    Schematic replayed{resolver};

    for (auto* target : {&schematic, &replayed}) {
        target->place(placement(1, "R1", "resistor"));
        target->place(placement(2, "GND1", "ground", {.x = pinOffset, .y = 0}));
        target->add(wire(3, {{.x = -pinOffset, .y = 0}, {.x = -pinOffset, .y = 10}}));
    }

    EXPECT_EQ(schematic.circuit().components.size(), 2u);
    EXPECT_EQ(toJson(schematic.circuit()), toJson(replayed.circuit()));
}

struct Rotation {
    std::int64_t degrees;
    Point firstPin;
    Point secondPin;
};

std::ostream& operator<<(std::ostream& stream, const Rotation& rotation)
{
    return stream << rotation.degrees;
}

class RotatedSchematicTests : public SchematicTests, public ::testing::WithParamInterface<Rotation> {};

TEST_P(RotatedSchematicTests, PinsTurnClockwiseAroundTheComponent)
{
    auto resistor = placement(1, "R1", "resistor", {.x = 100, .y = 200});
    resistor.rotation = GetParam().degrees;

    schematic.place(resistor);

    const std::vector<Pin> expected{{.name = "1", .position = GetParam().firstPin},
                                    {.name = "2", .position = GetParam().secondPin}};
    ASSERT_EQ(schematic.circuit().components.size(), 1u);
    EXPECT_EQ(schematic.circuit().components.front().pins, expected);
}

INSTANTIATE_TEST_SUITE_P(
    EveryRotation, RotatedSchematicTests,
    ::testing::Values(Rotation{0, {100 - pinOffset, 200}, {100 + pinOffset, 200}},
                      Rotation{90, {100, 200 - pinOffset}, {100, 200 + pinOffset}},
                      Rotation{180, {100 + pinOffset, 200}, {100 - pinOffset, 200}},
                      Rotation{270, {100, 200 + pinOffset}, {100, 200 - pinOffset}}),
    [](const auto& test) { return "Degrees" + std::to_string(test.param.degrees); });

class OccupiedSchematicTests : public SchematicTests {
protected:
    void SetUp() override
    {
        schematic.place(placement(1, "R1", "resistor"));
        schematic.add(wire(2, {{.x = 0, .y = 0}, {.x = 10, .y = 0}}));
    }
};

struct RejectedPlacement {
    std::string name;
    void (*damage)(PlaceComponent&);
};

std::ostream& operator<<(std::ostream& stream, const RejectedPlacement& rejected)
{
    return stream << rejected.name;
}

class RejectedPlacementSchematicTests : public OccupiedSchematicTests,
                                        public ::testing::WithParamInterface<RejectedPlacement> {};

TEST_P(RejectedPlacementSchematicTests, InvalidPlacementIsRejectedWithoutChanges)
{
    auto placed = placement(3, "R2", "resistor");
    GetParam().damage(placed);
    const auto before = schematic.circuit();

    EXPECT_THROW(schematic.place(placed), InvalidCircuit);

    EXPECT_EQ(schematic.circuit(), before);
}

INSTANTIATE_TEST_SUITE_P(
    EveryRule, RejectedPlacementSchematicTests,
    ::testing::Values(
        RejectedPlacement{"RepeatedReference", [](auto& placed) { placed.reference = "R1"; }},
        RejectedPlacement{"RepeatedReferenceInAnotherCase", [](auto& placed) { placed.reference = "r1"; }},
        RejectedPlacement{"UuidOfAComponent", [](auto& placed) { placed.id = uuid(1); }},
        RejectedPlacement{"UuidOfAComponentInAnotherCase", [](auto& placed) { placed.id = upperCaseUuid(1); }},
        RejectedPlacement{"UuidOfAWireInAnotherCase", [](auto& placed) { placed.id = upperCaseUuid(2); }},
        RejectedPlacement{"EmptyReference", [](auto& placed) { placed.reference = ""; }},
        RejectedPlacement{"ReferenceThatStartsWithADigit", [](auto& placed) { placed.reference = "1R"; }},
        RejectedPlacement{"ReferenceWithASpace", [](auto& placed) { placed.reference = "R 2"; }},
        RejectedPlacement{"ReferenceWithAnUnderscore", [](auto& placed) { placed.reference = "R_2"; }},
        RejectedPlacement{"ReferenceWithANewLine", [](auto& placed) { placed.reference = "R2\n.end"; }},
        RejectedPlacement{"ReferenceOutsideAscii", [](auto& placed) { placed.reference = "R\xC3\xB1"; }},
        RejectedPlacement{"UnknownComponent", [](auto& placed) { placed.library_id = "capacitor"; }},
        RejectedPlacement{"UnknownParameter", [](auto& placed) { placed.parameters = {{"power", 1.0}}; }},
        RejectedPlacement{"PinAboveTheRange", [](auto& placed) { placed.position.x = maximum - pinOffset + 1; }},
        RejectedPlacement{"PinBelowTheRange", [](auto& placed) { placed.position.x = minimum + pinOffset - 1; }},
        RejectedPlacement{"RotatedPinAboveTheRange",
                          [](auto& placed) {
                              placed.rotation = 90;
                              placed.position.y = maximum;
                          }},
        RejectedPlacement{"RotationOutsideTheSchema", [](auto& placed) { placed.rotation = 45; }},
        RejectedPlacement{"ParameterThatIsNotANumber",
                          [](auto& placed) {
                              placed.parameters = {{"resistance", std::numeric_limits<double>::quiet_NaN()}};
                          }},
        RejectedPlacement{"IdentifierThatIsNotAUuid", [](auto& placed) { placed.id = "abc"; }}),
    [](const auto& test) { return test.param.name; });

struct RejectedWire {
    std::string name;
    AddWire addition;
};

std::ostream& operator<<(std::ostream& stream, const RejectedWire& rejected)
{
    return stream << rejected.name;
}

class RejectedWireSchematicTests : public OccupiedSchematicTests,
                                   public ::testing::WithParamInterface<RejectedWire> {};

TEST_P(RejectedWireSchematicTests, InvalidWireIsRejectedWithoutChanges)
{
    const auto before = schematic.circuit();

    EXPECT_THROW(schematic.add(GetParam().addition), InvalidCircuit);

    EXPECT_EQ(schematic.circuit(), before);
}

const std::vector<Point> validPoints{{.x = 0, .y = 20}, {.x = 10, .y = 20}};

INSTANTIATE_TEST_SUITE_P(
    EveryRule, RejectedWireSchematicTests,
    ::testing::Values(
        RejectedWire{"NoPoints", wire(3, {})},
        RejectedWire{"OnePoint", wire(3, {{.x = 0, .y = 0}})},
        RejectedWire{"DiagonalSegment", wire(3, {{.x = 0, .y = 0}, {.x = 10, .y = 10}})},
        RejectedWire{"DiagonalLastSegment", wire(3, {{.x = 0, .y = 0}, {.x = 10, .y = 0}, {.x = 20, .y = 10}})},
        RejectedWire{"SegmentWithoutLength", wire(3, {{.x = 0, .y = 0}, {.x = 10, .y = 0}, {.x = 10, .y = 0}})},
        RejectedWire{"UuidOfAWire", wire(2, validPoints)},
        RejectedWire{"UuidOfAWireInAnotherCase", AddWire{.id = upperCaseUuid(2), .points = validPoints}},
        RejectedWire{"UuidOfAComponentInAnotherCase", AddWire{.id = upperCaseUuid(1), .points = validPoints}},
        RejectedWire{"IdentifierThatIsNotAUuid", AddWire{.id = "abc", .points = validPoints}}),
    [](const auto& test) { return test.param.name; });

}
