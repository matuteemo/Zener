#include "CanvasFixture.hpp"

#include <gtest/gtest.h>

#include <ostream>
#include <string>
#include <vector>

namespace {

using zener::contracts::AddWire;
using zener::contracts::Circuit;
using zener::contracts::Component;
using zener::contracts::PlaceComponent;
using zener::contracts::Point;
using zener::contracts::toJson;
using zener::ui::samples::CanvasFixture;
using zener::ui::samples::gridPoint;

using WiringCanvasTests = CanvasFixture;

Component resistorAt(std::string reference, Point position)
{
    return {.library_id = "resistor",
            .reference = std::move(reference),
            .position = position,
            .pins = {{.name = "1", .position = {position.x - gridPoint(2, 0).x, position.y}},
                     {.name = "2", .position = {position.x + gridPoint(2, 0).x, position.y}}}};
}

Circuit twoResistorsInLine()
{
    return {.components = {resistorAt("R1", gridPoint(-4, 0)), resistorAt("R2", gridPoint(4, 0))}};
}

TEST_F(WiringCanvasTests, ClickBetweenGridPointsPlacesAtTheClosestOne)
{
    canvas.startPlacement("resistor");
    const auto almostNext = canvas.toView(gridPoint(1, 0)) * 0.7 + canvas.toView(gridPoint(0, 1)) * 0.3;

    clickAt(almostNext);

    ASSERT_EQ(emitted<PlaceComponent>().size(), 1U);
    EXPECT_EQ(emitted<PlaceComponent>().front().position, gridPoint(1, 0));
}

TEST_F(WiringCanvasTests, PlacementNamesTheChosenComponentAndKeepsItsDefaults)
{
    canvas.startPlacement("led");

    click(gridPoint(3, -2));

    ASSERT_EQ(emitted<PlaceComponent>().size(), 1U);
    EXPECT_EQ(emitted<PlaceComponent>().front().library_id, "led");
    EXPECT_EQ(emitted<PlaceComponent>().front().position, gridPoint(3, -2));
    EXPECT_EQ(emitted<PlaceComponent>().front().rotation, 0);
    EXPECT_TRUE(emitted<PlaceComponent>().front().parameters.empty());
}

TEST_F(WiringCanvasTests, NewElementsHaveTheirOwnValidUuid)
{
    canvas.startPlacement("resistor");
    click(gridPoint(0, 0));
    click(gridPoint(0, 4));

    const auto placements = emitted<PlaceComponent>();

    ASSERT_EQ(placements.size(), 2U);
    EXPECT_NE(placements.front().id, placements.back().id);
    EXPECT_NO_THROW(toJson(commands.front()));
    EXPECT_NO_THROW(toJson(commands.back()));
}

TEST_F(WiringCanvasTests, PlacementAfterEscapeEmitsNothing)
{
    canvas.startPlacement("resistor");
    click(gridPoint(0, 0));

    press(Qt::Key_Escape);
    click(gridPoint(0, 4));

    EXPECT_EQ(commands.size(), 1U);
}

struct RotationCase {
    std::string name;
    int presses;
    int expected;
};

void PrintTo(const RotationCase& rotation, std::ostream* output)
{
    *output << rotation.name;
}

class WiringCanvasRotationTests : public CanvasFixture, public ::testing::WithParamInterface<RotationCase> {};

TEST_P(WiringCanvasRotationTests, EachPressTurnsTheComponentClockwise)
{
    canvas.startPlacement("resistor");
    for (int count = 0; count < GetParam().presses; ++count) {
        press(Qt::Key_R);
    }

    click(gridPoint(0, 0));

    ASSERT_EQ(emitted<PlaceComponent>().size(), 1U);
    EXPECT_EQ(emitted<PlaceComponent>().front().rotation, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(Presses, WiringCanvasRotationTests,
                         ::testing::Values(RotationCase{"Once", 1, 90}, RotationCase{"Twice", 2, 180},
                                           RotationCase{"ThreeTimes", 3, 270}, RotationCase{"FullTurn", 4, 0}),
                         [](const auto& tested) { return tested.param.name; });

struct ReferenceCase {
    std::string name;
    std::string libraryId;
    std::vector<std::string> used;
    std::string expected;
};

void PrintTo(const ReferenceCase& reference, std::ostream* output)
{
    *output << reference.name;
}

class WiringCanvasReferenceTests : public CanvasFixture, public ::testing::WithParamInterface<ReferenceCase> {};

TEST_P(WiringCanvasReferenceTests, PlacementTakesTheFirstFreeReference)
{
    Circuit circuit;
    for (const auto& reference : GetParam().used) {
        circuit.components.push_back({.library_id = "ground", .reference = reference});
    }
    canvas.setCircuit(circuit, {.componentPins = {circuit.components.size(), std::vector<std::size_t>{}}});
    canvas.startPlacement(GetParam().libraryId);

    click(gridPoint(0, 0));

    ASSERT_EQ(emitted<PlaceComponent>().size(), 1U);
    EXPECT_EQ(emitted<PlaceComponent>().front().reference, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(
    References, WiringCanvasReferenceTests,
    ::testing::Values(ReferenceCase{"GapInAnyLetterCase", "resistor", {"r1", "R3"}, "R2"},
                      ReferenceCase{"AfterTheLast", "resistor", {"R1", "R2"}, "R3"},
                      ReferenceCase{"Resistor", "resistor", {"D1"}, "R1"}, ReferenceCase{"Led", "led", {}, "D1"},
                      ReferenceCase{"Switch", "switch", {}, "S1"}, ReferenceCase{"Source", "dc_source", {}, "V1"},
                      ReferenceCase{"Ground", "ground", {}, "GND1"}),
    [](const auto& tested) { return tested.param.name; });

TEST_F(WiringCanvasTests, WireBetweenTwoPinsEndsAtTheSecondPin)
{
    canvas.setCircuit(twoResistorsInLine(), {.componentPins = {{0, 1}, {2, 3}}});

    click(gridPoint(-2, 0));
    click(gridPoint(2, 0));

    ASSERT_EQ(emitted<AddWire>().size(), 1U);
    EXPECT_EQ(emitted<AddWire>().front().points, (std::vector{gridPoint(-2, 0), gridPoint(2, 0)}));
    EXPECT_NO_THROW(toJson(commands.front()));
}

TEST_F(WiringCanvasTests, DoubleClickOnAPinEmitsASingleWire)
{
    canvas.setCircuit(twoResistorsInLine(), {.componentPins = {{0, 1}, {2, 3}}});
    click(gridPoint(-2, 0));

    doubleClick(gridPoint(2, 0));
    press(Qt::Key_Return);

    EXPECT_EQ(commands.size(), 1U);
}

TEST_F(WiringCanvasTests, PointThatIsNotAlignedGetsAHorizontalSegmentFirst)
{
    click(gridPoint(0, 0));
    click(gridPoint(3, 2));

    press(Qt::Key_Return);

    ASSERT_EQ(emitted<AddWire>().size(), 1U);
    EXPECT_EQ(emitted<AddWire>().front().points, (std::vector{gridPoint(0, 0), gridPoint(3, 0), gridPoint(3, 2)}));
}

TEST_F(WiringCanvasTests, ClickOnAnotherWireEndsTheWireThere)
{
    canvas.setCircuit({.wires = {{.points = {gridPoint(3, -4), gridPoint(3, 4)}}}}, {.wires = {0}});
    click(gridPoint(0, 0));

    click(gridPoint(3, 0));

    ASSERT_EQ(emitted<AddWire>().size(), 1U);
    EXPECT_EQ(emitted<AddWire>().front().points, (std::vector{gridPoint(0, 0), gridPoint(3, 0)}));
}

TEST_F(WiringCanvasTests, DoubleClickEndsALooseWireWithThatPointOnce)
{
    click(gridPoint(0, 0));

    doubleClick(gridPoint(5, 0));

    ASSERT_EQ(emitted<AddWire>().size(), 1U);
    EXPECT_EQ(emitted<AddWire>().front().points, (std::vector{gridPoint(0, 0), gridPoint(5, 0)}));
}

TEST_F(WiringCanvasTests, RepeatedPointIsIgnored)
{
    click(gridPoint(0, 0));
    click(gridPoint(0, 0));
    click(gridPoint(4, 0));
    click(gridPoint(4, 0));

    press(Qt::Key_Enter);

    ASSERT_EQ(emitted<AddWire>().size(), 1U);
    EXPECT_EQ(emitted<AddWire>().front().points, (std::vector{gridPoint(0, 0), gridPoint(4, 0)}));
}

TEST_F(WiringCanvasTests, WireWithASinglePointIsDiscarded)
{
    doubleClick(gridPoint(0, 0));
    click(gridPoint(1, 1));
    press(Qt::Key_Return);

    click(gridPoint(2, 2));
    click(gridPoint(4, 2));
    press(Qt::Key_Return);

    ASSERT_EQ(emitted<AddWire>().size(), 1U);
    EXPECT_EQ(emitted<AddWire>().front().points, (std::vector{gridPoint(2, 2), gridPoint(4, 2)}));
}

TEST_F(WiringCanvasTests, EscapeCancelsTheWireAndTheNextClickStartsAnother)
{
    click(gridPoint(0, 0));
    click(gridPoint(4, 0));

    press(Qt::Key_Escape);
    click(gridPoint(1, 3));
    click(gridPoint(5, 3));
    press(Qt::Key_Return);

    ASSERT_EQ(emitted<AddWire>().size(), 1U);
    EXPECT_EQ(emitted<AddWire>().front().points, (std::vector{gridPoint(1, 3), gridPoint(5, 3)}));
}

}
