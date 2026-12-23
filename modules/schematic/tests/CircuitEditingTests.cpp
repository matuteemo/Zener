#include "SampleCircuits.hpp"

#include <zener/schematic/Connectivity.hpp>
#include <zener/schematic/InvalidCircuit.hpp>
#include <zener/schematic/NetlistCompiler.hpp>
#include <zener/schematic/Schematic.hpp>
#include <zener/schematic/UnknownElement.hpp>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

namespace {

using ::testing::Contains;
using ::testing::HasSubstr;
using zener::contracts::ComponentDescriptor;
using zener::contracts::Point;
using zener::contracts::Wire;
using zener::schematic::compileNetlist;
using zener::schematic::findNets;
using zener::schematic::InvalidCircuit;
using zener::schematic::Schematic;
using zener::schematic::UnknownElement;
using zener::schematic::samples::horizontalPins;
using zener::schematic::samples::placement;
using zener::schematic::samples::upperCaseUuid;
using zener::schematic::samples::uuid;
using zener::schematic::samples::wire;

constexpr std::int64_t gridPitch = 2540000;
constexpr auto maximum = std::numeric_limits<std::int64_t>::max();
constexpr int first = 1;
constexpr int second = 2;
constexpr int joint = 3;
constexpr int branch = 4;
constexpr int absent = 9;

constexpr Point at(std::int64_t column, std::int64_t row)
{
    return {.x = column * gridPitch, .y = row * gridPitch};
}

class EditingResolver final : public zener::contracts::IComponentResolver {
public:
    std::optional<ComponentDescriptor> resolve(std::string_view libraryId) const override
    {
        if (libraryId == "ground") {
            return ComponentDescriptor{.id = "ground", .pins = {{.name = "gnd", .position = {}}}};
        }
        if (libraryId == "source") {
            return ComponentDescriptor{
                .id = "source",
                .pins = horizontalPins("positive", "negative"),
                .parameters = {{"voltage", 5.0}, {"internal_resistance", 0.1}},
                .positive = {{"internal_resistance"}},
                .model = {"V{ref} {pin.positive} {pin.negative} {param.voltage} {param.internal_resistance}"}};
        }
        return ComponentDescriptor{.id = "resistor",
                                   .pins = horizontalPins("1", "2"),
                                   .parameters = {{"resistance", 1000.0}},
                                   .positive = {{"resistance"}},
                                   .model = {"R{ref} {pin.1} {pin.2} {param.resistance}"}};
    }
};

class CircuitEditingTests : public ::testing::Test {
protected:
    void SetUp() override
    {
        schematic.place(placement(first, "R1", "resistor", at(0, 0)));
        schematic.place(placement(second, "R2", "resistor", at(10, 0)));
    }

    void move(int number, Point offset) { schematic.move({.element_ids = {uuid(number)}, .offset = offset}); }

    std::vector<Point> pointsOf(int number) const
    {
        const auto& wires = schematic.circuit().wires;
        const auto found = std::ranges::find(wires, uuid(number), &Wire::id);
        return found == wires.end() ? std::vector<Point>{} : found->points;
    }

    bool resistorsAreConnected() const
    {
        const auto nets = findNets(schematic.circuit());
        return nets.componentPins.at(0).at(1) == nets.componentPins.at(1).at(0);
    }

    const EditingResolver resolver;
    Schematic schematic{resolver};
};

bool isOrthogonal(const std::vector<Point>& points)
{
    return std::ranges::adjacent_find(points, [](Point left, Point right) {
               return (left.x == right.x) == (left.y == right.y);
           }) == points.end();
}

TEST_F(CircuitEditingTests, SeveralElementsMoveByTheSameOffset)
{
    schematic.add(wire(joint, {at(2, 0), at(8, 0)}));
    auto expected = schematic.circuit();
    for (auto& component : expected.components) {
        component.position = {component.position.x + at(3, 0).x, component.position.y + at(0, -4).y};
        for (auto& pin : component.pins) {
            pin.position = {pin.position.x + at(3, 0).x, pin.position.y + at(0, -4).y};
        }
    }
    expected.wires.front().points = {at(5, -4), at(11, -4)};

    schematic.move({.element_ids = {uuid(first), uuid(second), uuid(joint)}, .offset = at(3, -4)});

    EXPECT_EQ(schematic.circuit(), expected);
    EXPECT_TRUE(resistorsAreConnected());
}

TEST_F(CircuitEditingTests, ComponentThatIsNotNamedKeepsItsPosition)
{
    const auto untouched = schematic.circuit().components.back();

    move(first, at(1, 1));

    EXPECT_EQ(schematic.circuit().components.front().position, at(1, 1));
    EXPECT_EQ(schematic.circuit().components.back(), untouched);
}

TEST_F(CircuitEditingTests, ElementNamedTwiceMovesOnce)
{
    schematic.move({.element_ids = {uuid(first), upperCaseUuid(first)}, .offset = at(0, 2)});

    EXPECT_EQ(schematic.circuit().components.front().position, at(0, 2));
}

TEST_F(CircuitEditingTests, WireBetweenTwoMovedComponentsStaysStraight)
{
    schematic.add(wire(joint, {at(2, 0), at(8, 0)}));

    schematic.move({.element_ids = {uuid(first), uuid(second)}, .offset = at(1, 3)});

    EXPECT_EQ(pointsOf(joint), (std::vector{at(3, 3), at(9, 3)}));
}

TEST_F(CircuitEditingTests, WireThatEndsOnAMovedWireFollowsIt)
{
    schematic.add(wire(joint, {at(0, 6), at(6, 6)}));
    schematic.add(wire(branch, {at(3, 6), at(3, 12)}));

    move(joint, at(0, -2));

    EXPECT_EQ(pointsOf(joint), (std::vector{at(0, 4), at(6, 4)}));
    EXPECT_EQ(pointsOf(branch), (std::vector{at(3, 4), at(3, 12)}));
}

struct FollowingWire {
    std::string name;
    std::vector<Point> before;
    Point offset;
    std::vector<Point> after;
};

void PrintTo(const FollowingWire& tested, std::ostream* output)
{
    *output << tested.name;
}

class FollowingWireEditingTests : public CircuitEditingTests, public ::testing::WithParamInterface<FollowingWire> {};

TEST_P(FollowingWireEditingTests, WireFollowsThePinOfTheMovedComponent)
{
    schematic.add(wire(joint, GetParam().before));

    move(first, GetParam().offset);

    EXPECT_EQ(pointsOf(joint), GetParam().after);
}

INSTANTIATE_TEST_SUITE_P(
    EveryShape, FollowingWireEditingTests,
    ::testing::Values(
        FollowingWire{"AlongTheWire", {at(2, 0), at(8, 0)}, at(3, 0), {at(5, 0), at(8, 0)}},
        FollowingWire{"AcrossTheWire", {at(2, 0), at(8, 0)}, at(0, 3), {at(2, 3), at(2, 0), at(8, 0)}},
        FollowingWire{"AcrossByItsLastPoint", {at(8, 0), at(2, 0)}, at(0, 3), {at(8, 0), at(2, 0), at(2, 3)}},
        FollowingWire{"AcrossAVerticalWire", {at(2, 0), at(2, 6)}, at(4, 0), {at(6, 0), at(2, 0), at(2, 6)}},
        FollowingWire{"InBothDirections", {at(2, 0), at(8, 0)}, at(1, 3), {at(3, 3), at(3, 0), at(8, 0)}},
        FollowingWire{"CornerThatSlides", {at(2, 0), at(6, 0), at(6, 5)}, at(1, 2), {at(3, 2), at(6, 2), at(6, 5)}},
        FollowingWire{"CornerThatStays", {at(2, 0), at(6, 0), at(6, 5)}, at(1, 0), {at(3, 0), at(6, 0), at(6, 5)}},
        FollowingWire{"CornerThatReachesTheEnd", {at(2, 0), at(6, 0), at(6, 5)}, at(0, 5), {at(2, 5), at(6, 5)}},
        FollowingWire{"PinThatReachesTheCorner", {at(2, 0), at(6, 0), at(6, 5)}, at(4, 0), {at(6, 0), at(6, 5)}}),
    [](const auto& tested) { return tested.param.name; });

TEST_F(CircuitEditingTests, RepeatedMovementsAddOneCornerAtMost)
{
    struct Step {
        int number;
        Point offset;
    };
    schematic.add(wire(joint, {at(2, 0), at(8, 0)}));
    const std::vector<Step> steps{{first, at(0, 3)},  {first, at(1, 0)},  {second, at(0, -2)}, {first, at(-2, -5)},
                                  {first, at(0, -3)}, {second, at(2, 1)}, {first, at(3, 6)},   {second, at(0, 4)},
                                  {first, at(-1, 0)}, {first, at(0, -1)}};

    for (const auto& step : steps) {
        move(step.number, step.offset);

        EXPECT_LE(pointsOf(joint).size(), 3U);
        EXPECT_TRUE(isOrthogonal(pointsOf(joint)));
        EXPECT_TRUE(resistorsAreConnected());
    }
    EXPECT_EQ(schematic.circuit().components.front().position, at(1, 0));
}

TEST_F(CircuitEditingTests, ExtraPointOnAStraightWireDoesNotAddASecondCorner)
{
    schematic.add(wire(joint, {at(2, 0), at(5, 0), at(8, 0)}));

    move(first, at(0, 3));
    move(second, at(0, -2));

    EXPECT_EQ(pointsOf(joint), (std::vector{at(2, 3), at(2, -2), at(8, -2)}));
    EXPECT_TRUE(resistorsAreConnected());
}

struct Branch {
    std::string name;
    std::vector<Point> points;
};

void PrintTo(const Branch& tested, std::ostream* output)
{
    *output << tested.name;
}

class BranchEditingTests : public CircuitEditingTests, public ::testing::WithParamInterface<Branch> {};

TEST_P(BranchEditingTests, BranchNextToACornerStaysConnected)
{
    schematic.add(wire(joint, {at(2, 0), at(6, 0), at(6, 5)}));
    schematic.add(wire(branch, GetParam().points));

    move(first, at(0, 4));

    const auto nets = findNets(schematic.circuit());
    EXPECT_EQ(pointsOf(joint), (std::vector{at(2, 4), at(2, 0), at(6, 0), at(6, 5)}));
    EXPECT_EQ(pointsOf(branch), GetParam().points);
    EXPECT_EQ(nets.wires.at(0), nets.wires.at(1));
}

INSTANTIATE_TEST_SUITE_P(EverySegment, BranchEditingTests,
                         ::testing::Values(Branch{"OnTheFirstSegment", {at(4, 0), at(4, -5)}},
                                           Branch{"OnTheCorner", {at(6, 0), at(6, -5)}},
                                           Branch{"OnTheSecondSegment", {at(6, 3), at(9, 3)}}),
                         [](const auto& tested) { return tested.param.name; });

TEST_F(CircuitEditingTests, WireWithoutLengthDisappears)
{
    schematic.add(wire(joint, {at(2, 0), at(8, 0)}));

    move(first, at(6, 0));

    EXPECT_TRUE(schematic.circuit().wires.empty());
    EXPECT_TRUE(resistorsAreConnected());
}

TEST_F(CircuitEditingTests, DeletedComponentLeavesItsWire)
{
    schematic.add(wire(joint, {at(2, 0), at(8, 0)}));
    const auto before = schematic.circuit();

    schematic.remove({.element_ids = {uuid(first)}});

    ASSERT_EQ(schematic.circuit().components.size(), 1U);
    EXPECT_EQ(schematic.circuit().components.front(), before.components.back());
    EXPECT_EQ(schematic.circuit().wires, before.wires);
}

TEST_F(CircuitEditingTests, ComponentsAndWiresAreDeletedTogether)
{
    schematic.add(wire(joint, {at(2, 0), at(8, 0)}));

    schematic.remove({.element_ids = {uuid(first), uuid(joint)}});

    EXPECT_EQ(schematic.circuit().components.size(), 1U);
    EXPECT_TRUE(schematic.circuit().wires.empty());
}

TEST_F(CircuitEditingTests, ReferenceOfADeletedComponentIsFree)
{
    schematic.remove({.element_ids = {uuid(first)}});

    EXPECT_NO_THROW(schematic.place(placement(branch, "R1", "resistor", at(0, 5))));

    EXPECT_EQ(schematic.circuit().components.size(), 2U);
}

TEST_F(CircuitEditingTests, ChangedParameterReachesTheNetlistAndTheOthersStay)
{
    Schematic supply{resolver};
    supply.place(placement(1, "V1", "source"));
    supply.place(placement(2, "GND1", "ground", at(-2, 0)));
    supply.place(placement(3, "GND2", "ground", at(2, 0)));

    supply.change({.component_id = uuid(1), .parameters = {{"voltage", 9.0}}});

    EXPECT_THAT(compileNetlist(supply.circuit(), resolver), Contains("VV1 0 0 9 0.1"));
}

TEST_F(CircuitEditingTests, ElementsAreFoundInAnyLetterCase)
{
    schematic.move({.element_ids = {upperCaseUuid(first)}, .offset = at(0, 2)});
    schematic.change({.component_id = upperCaseUuid(first), .parameters = {{"resistance", 47.0}}});
    schematic.remove({.element_ids = {upperCaseUuid(second)}});

    ASSERT_EQ(schematic.circuit().components.size(), 1U);
    EXPECT_EQ(schematic.circuit().components.front().position, at(0, 2));
    EXPECT_DOUBLE_EQ(schematic.circuit().components.front().parameters.at("resistance"), 47.0);
}

TEST_F(CircuitEditingTests, EditionOfAnElementThatDoesNotExistThrowsUnknownElement)
{
    EXPECT_THROW(schematic.move({.element_ids = {uuid(absent)}, .offset = at(1, 0)}), UnknownElement);
    EXPECT_THROW(schematic.remove({.element_ids = {uuid(absent)}}), UnknownElement);
    EXPECT_THROW(schematic.change({.component_id = uuid(absent), .parameters = {}}), UnknownElement);
}

struct RejectedEdition {
    std::string name;
    std::function<void(Schematic&)> edit;
    std::string culprit;
};

void PrintTo(const RejectedEdition& rejected, std::ostream* output)
{
    *output << rejected.name;
}

std::function<void(Schematic&)> changeResistance(double value)
{
    return [value](Schematic& target) {
        target.change({.component_id = uuid(first), .parameters = {{"resistance", value}}});
    };
}

class RejectedEditingTests : public CircuitEditingTests, public ::testing::WithParamInterface<RejectedEdition> {};

TEST_P(RejectedEditingTests, InvalidEditionIsRejectedWithoutChanges)
{
    schematic.add(wire(joint, {at(2, 0), at(8, 0)}));
    const auto before = schematic.circuit();

    EXPECT_THAT([&] { GetParam().edit(schematic); },
                ::testing::ThrowsMessage<InvalidCircuit>(HasSubstr(GetParam().culprit)));

    EXPECT_EQ(schematic.circuit(), before);
}

INSTANTIATE_TEST_SUITE_P(
    EveryRule, RejectedEditingTests,
    ::testing::Values(
        RejectedEdition{"MovedElementThatDoesNotExist",
                        [](Schematic& target) {
                            target.move({.element_ids = {uuid(first), uuid(absent)}, .offset = at(1, 0)});
                        },
                        uuid(absent)},
        RejectedEdition{"PinOutOfRange",
                        [](Schematic& target) {
                            target.move({.element_ids = {uuid(second), uuid(first)}, .offset = {.x = maximum, .y = 0}});
                        },
                        ""},
        RejectedEdition{"WireOutOfRange",
                        [](Schematic& target) {
                            target.move({.element_ids = {uuid(joint)}, .offset = {.x = maximum, .y = 0}});
                        },
                        ""},
        RejectedEdition{"DeletedElementThatDoesNotExist",
                        [](Schematic& target) { target.remove({.element_ids = {uuid(first), uuid(absent)}}); },
                        uuid(absent)},
        RejectedEdition{"ParametersOfAComponentThatDoesNotExist",
                        [](Schematic& target) {
                            target.change({.component_id = uuid(absent), .parameters = {{"resistance", 1.0}}});
                        },
                        uuid(absent)},
        RejectedEdition{"ParametersOfAWire",
                        [](Schematic& target) {
                            target.change({.component_id = uuid(joint), .parameters = {{"resistance", 1.0}}});
                        },
                        uuid(joint)},
        RejectedEdition{"UnknownParameterAfterAValidOne",
                        [](Schematic& target) {
                            target.change(
                                {.component_id = uuid(first), .parameters = {{"resistance", 1.0}, {"voltage", 1.0}}});
                        },
                        "voltage"},
        RejectedEdition{"ResistanceThatIsNotFinite", changeResistance(std::numeric_limits<double>::infinity()),
                        "resistance"},
        RejectedEdition{"ResistanceOfZero", changeResistance(0.0), "resistance"},
        RejectedEdition{"NegativeResistance", changeResistance(-1.0), "resistance"},
        RejectedEdition{"PlacementWithAResistanceOfZero",
                        [](Schematic& target) {
                            auto placed = placement(branch, "R3", "resistor", at(0, 5));
                            placed.parameters = {{"resistance", 0.0}};
                            target.place(placed);
                        },
                        "resistance"}),
    [](const auto& tested) { return tested.param.name; });

}
