#include "GestureFixture.hpp"

#include <gtest/gtest.h>

#include <ostream>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

using zener::contracts::AddWire;
using zener::contracts::Circuit;
using zener::contracts::Component;
using zener::contracts::Point;
using zener::ui::samples::GestureFixture;
using zener::ui::samples::gridPoint;

using Ids = std::set<std::string>;

const Point firstBody = gridPoint(-8, 0);
const Point secondBody = gridPoint(8, 0);
const Point wireMiddle = gridPoint(0, 6);

Component resistor(std::string id, Point position)
{
    return {.id = id,
            .library_id = "resistor",
            .reference = std::move(id),
            .position = position,
            .pins = {{.name = "1", .position = {position.x - gridPoint(2, 0).x, position.y}},
                     {.name = "2", .position = {position.x + gridPoint(2, 0).x, position.y}}}};
}

class WiringCanvasSelectionTests : public GestureFixture {
protected:
    void SetUp() override
    {
        GestureFixture::SetUp();
        canvas.setCircuit({.components = {resistor("R1", firstBody), resistor("R2", secondBody)},
                           .wires = {{.id = "W1", .points = {gridPoint(-4, 6), gridPoint(4, 6)}}}},
                          {.componentPins = {{0, 1}, {2, 3}}, .wires = {4}});
    }

    QPointF view(std::int64_t column, std::int64_t row) const
    {
        return canvas.toView(gridPoint(column, row));
    }
};

TEST_F(WiringCanvasSelectionTests, ClickOnABodySelectsOnlyThatComponent)
{
    click(firstBody);

    click(secondBody);

    EXPECT_EQ(canvas.selection(), Ids{"R2"});
}

TEST_F(WiringCanvasSelectionTests, ClickOnABodyStartsNoWire)
{
    click(firstBody);
    click(gridPoint(0, -4));
    click(gridPoint(3, -4));

    press(Qt::Key_Return);

    ASSERT_EQ(emitted<AddWire>().size(), 1U);
    EXPECT_EQ(emitted<AddWire>().front().points, (std::vector{gridPoint(0, -4), gridPoint(3, -4)}));
}

TEST_F(WiringCanvasSelectionTests, ControlClickAddsAndRemovesComponents)
{
    controlClickAt(canvas.toView(firstBody));
    controlClickAt(canvas.toView(secondBody));
    const auto both = canvas.selection();

    controlClickAt(canvas.toView(firstBody));

    EXPECT_EQ(both, (Ids{"R1", "R2"}));
    EXPECT_EQ(canvas.selection(), Ids{"R2"});
}

TEST_F(WiringCanvasSelectionTests, ControlClickSelectsAWireWithoutDrawing)
{
    controlClickAt(canvas.toView(wireMiddle));

    press(Qt::Key_Return);

    EXPECT_EQ(canvas.selection(), Ids{"W1"});
    EXPECT_TRUE(commands.empty());
}

TEST_F(WiringCanvasSelectionTests, BoxWithControlAddsToTheSelection)
{
    click(secondBody);

    drag(view(-6, 4), view(6, 8), Qt::LeftButton, Qt::ControlModifier);

    EXPECT_EQ(canvas.selection(), (Ids{"R2", "W1"}));
}

TEST_F(WiringCanvasSelectionTests, BoxStartsNoWire)
{
    drag(view(-12, -3), view(-4, 3));
    click(gridPoint(0, -4));
    click(gridPoint(3, -4));

    press(Qt::Key_Return);

    ASSERT_EQ(emitted<AddWire>().size(), 1U);
    EXPECT_EQ(emitted<AddWire>().front().points, (std::vector{gridPoint(0, -4), gridPoint(3, -4)}));
}

TEST_F(WiringCanvasSelectionTests, EscapeClearsTheSelection)
{
    click(firstBody);
    const auto before = canvas.selection();

    press(Qt::Key_Escape);

    EXPECT_EQ(before, Ids{"R1"});
    EXPECT_TRUE(canvas.selection().empty());
}

TEST_F(WiringCanvasSelectionTests, ClickOutsideEveryComponentClearsTheSelection)
{
    click(firstBody);
    const auto before = canvas.selection();

    click(gridPoint(0, -4));

    EXPECT_EQ(before, Ids{"R1"});
    EXPECT_TRUE(canvas.selection().empty());
}

TEST_F(WiringCanvasSelectionTests, ElementMissingFromTheNewCircuitIsDeselected)
{
    controlClickAt(canvas.toView(firstBody));
    controlClickAt(canvas.toView(secondBody));

    canvas.setCircuit({.components = {resistor("R2", secondBody)}}, {.componentPins = {{0, 1}}, .wires = {}});

    EXPECT_EQ(canvas.selection(), Ids{"R2"});
}

TEST_F(WiringCanvasSelectionTests, SelectedElementsLookDifferentUntilTheyAreDeselected)
{
    moveTo(firstBody);
    const auto before = image();

    controlClickAt(canvas.toView(firstBody));
    const auto selected = image();
    controlClickAt(canvas.toView(firstBody));

    EXPECT_NE(selected, before);
    EXPECT_EQ(image(), before);
}

TEST_F(WiringCanvasSelectionTests, BoxIsShownOnlyWhileItIsDragged)
{
    const auto before = image();

    startDrag(view(0, -8), view(5, -4));
    const auto during = image();
    drag(view(0, -8), view(5, -4));

    EXPECT_NE(during, before);
    EXPECT_EQ(image(), before);
}

struct BoxCase {
    std::string name;
    Point from;
    Point to;
};

void PrintTo(const BoxCase& box, std::ostream* output)
{
    *output << box.name;
}

class WiringCanvasBoxTests : public WiringCanvasSelectionTests, public ::testing::WithParamInterface<BoxCase> {};

TEST_P(WiringCanvasBoxTests, OnlyElementsCompletelyInsideAreSelected)
{
    click(secondBody);

    drag(canvas.toView(GetParam().from), canvas.toView(GetParam().to));

    EXPECT_EQ(canvas.selection(), Ids{"R1"});
}

INSTANTIATE_TEST_SUITE_P(Directions, WiringCanvasBoxTests,
                         ::testing::Values(BoxCase{"DownRight", gridPoint(-12, -3), gridPoint(8, 3)},
                                           BoxCase{"DownLeft", gridPoint(9, -3), gridPoint(-12, 3)},
                                           BoxCase{"UpRight", gridPoint(-12, 3), gridPoint(9, -3)},
                                           BoxCase{"UpLeft", gridPoint(9, 3), gridPoint(-12, -3)}),
                         [](const auto& tested) { return tested.param.name; });

struct ReferencePlace {
    std::string name;
    Point place;
};

void PrintTo(const ReferencePlace& tested, std::ostream* output)
{
    *output << tested.name;
}

class WiringCanvasReferenceSelectionTests : public WiringCanvasSelectionTests,
                                            public ::testing::WithParamInterface<ReferencePlace> {
protected:
    void SetUp() override
    {
        WiringCanvasSelectionTests::SetUp();
        showReferenceAt(GetParam().place);
    }

    void showReferenceAt(Point place)
    {
        auto named = resistor("R1", firstBody);
        named.reference_offset = Point{.x = place.x - firstBody.x, .y = place.y - firstBody.y};
        canvas.setCircuit({.components = {named, resistor("R2", secondBody)},
                           .wires = {{.id = "W1", .points = {gridPoint(-4, 6), gridPoint(4, 6)}}}},
                          {.componentPins = {{0, 1}, {2, 3}}, .wires = {4}});
    }
};

TEST_P(WiringCanvasReferenceSelectionTests, ClickOnTheTextSelectsItsComponent)
{
    click(GetParam().place);

    press(Qt::Key_Return);

    EXPECT_EQ(canvas.selection(), Ids{"R1"});
    EXPECT_TRUE(commands.empty());
}

TEST_P(WiringCanvasReferenceSelectionTests, ControlClickOnTheTextSelectsItsComponent)
{
    controlClickAt(canvas.toView(GetParam().place));

    EXPECT_EQ(canvas.selection(), Ids{"R1"});
}

INSTANTIATE_TEST_SUITE_P(CoveredElements, WiringCanvasReferenceSelectionTests,
                         ::testing::Values(ReferencePlace{"Component", secondBody},
                                           ReferencePlace{"Wire", wireMiddle}),
                         [](const auto& tested) { return tested.param.name; });

}
