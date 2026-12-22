#include "GestureFixture.hpp"

#include <gtest/gtest.h>

#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

using zener::contracts::AddWire;
using zener::contracts::Component;
using zener::contracts::DeleteElements;
using zener::contracts::MoveElements;
using zener::contracts::Point;
using zener::ui::SchematicCanvas;
using zener::ui::samples::GestureFixture;
using zener::ui::samples::gridPoint;

using Ids = std::set<std::string>;

const Point firstBody = gridPoint(-8, 0);
const Point secondBody = gridPoint(8, 0);
const Point bodyWithoutParameters = gridPoint(0, -10);
const Point wireMiddle = gridPoint(0, 6);
const Point emptyPlace = gridPoint(0, -4);

Component resistor(std::string id, Point position, std::map<std::string, double> parameters = {{"resistance", 1000.0}})
{
    return {.id = id,
            .library_id = "resistor",
            .reference = std::move(id),
            .position = position,
            .parameters = std::move(parameters),
            .pins = {{.name = "1", .position = {position.x - gridPoint(2, 0).x, position.y}},
                     {.name = "2", .position = {position.x + gridPoint(2, 0).x, position.y}}}};
}

Ids idsOf(const std::vector<std::string>& elements)
{
    return {elements.begin(), elements.end()};
}

class WiringCanvasEditingTests : public GestureFixture {
protected:
    void SetUp() override
    {
        GestureFixture::SetUp();
        QObject::connect(&canvas, &SchematicCanvas::editRequested,
                         [this](const std::string& id) { edited.push_back(id); });
        canvas.setCircuit({.components = {resistor("R1", firstBody), resistor("R2", secondBody),
                                          resistor("R3", bodyWithoutParameters, {})},
                           .wires = {{.id = "W1", .points = {gridPoint(-4, 6), gridPoint(4, 6)}}}},
                          {.componentPins = {{0, 1}, {2, 3}, {4, 5}}, .wires = {6}});
    }

    QPointF view(std::int64_t column, std::int64_t row) const { return canvas.toView(gridPoint(column, row)); }

    void releaseAt(QPointF position)
    {
        QMouseEvent event(QEvent::MouseButtonRelease, position, canvas.mapToGlobal(position), Qt::LeftButton,
                          Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&canvas, &event);
    }

    std::vector<std::string> edited;
};

TEST_F(WiringCanvasEditingTests, DragOfASelectedComponentMovesTheWholeSelection)
{
    controlClickAt(canvas.toView(firstBody));
    controlClickAt(canvas.toView(secondBody));
    controlClickAt(canvas.toView(wireMiddle));

    drag(view(-8, 0), view(-6, 0));

    ASSERT_EQ(commands.size(), 1U);
    ASSERT_EQ(emitted<MoveElements>().size(), 1U);
    EXPECT_EQ(idsOf(emitted<MoveElements>().front().element_ids), (Ids{"R1", "R2", "W1"}));
    EXPECT_EQ(emitted<MoveElements>().front().offset, gridPoint(2, 0));
}

TEST_F(WiringCanvasEditingTests, DragOfAnotherComponentSelectsAndMovesOnlyIt)
{
    click(firstBody);

    drag(view(8, 0), view(8, 3));

    ASSERT_EQ(emitted<MoveElements>().size(), 1U);
    EXPECT_EQ(emitted<MoveElements>().front().element_ids, std::vector<std::string>{"R2"});
    EXPECT_EQ(emitted<MoveElements>().front().offset, gridPoint(0, 3));
    EXPECT_EQ(canvas.selection(), Ids{"R2"});
}

TEST_F(WiringCanvasEditingTests, OffsetIsAWholeNumberOfGridSteps)
{
    drag(view(-8, 0), view(-5, 2) + QPointF(6, -7));

    ASSERT_EQ(emitted<MoveElements>().size(), 1U);
    EXPECT_EQ(emitted<MoveElements>().front().offset, gridPoint(3, 2));
}

TEST_F(WiringCanvasEditingTests, DraggedComponentIsPreviewedUntilTheButtonIsReleased)
{
    const auto newPin = view(-10, 4).toPoint();
    const auto before = image();

    startDrag(view(-8, 0), view(-8, 4));
    const auto during = image();
    const auto commandsDuringTheDrag = commands.size();
    releaseAt(view(-8, 4));

    EXPECT_NE(during.pixel(newPin), before.pixel(newPin));
    EXPECT_EQ(image().pixel(newPin), before.pixel(newPin));
    EXPECT_EQ(commandsDuringTheDrag, 0U);
    EXPECT_EQ(emitted<MoveElements>().size(), 1U);
}

TEST_F(WiringCanvasEditingTests, EscapeCancelsOnlyTheCurrentDrag)
{
    startDrag(view(-8, 0), view(-8, 4));
    press(Qt::Key_Escape);
    releaseAt(view(-8, 4));

    drag(view(8, 0), view(8, 3));

    ASSERT_EQ(emitted<MoveElements>().size(), 1U);
    EXPECT_EQ(emitted<MoveElements>().front().element_ids, std::vector<std::string>{"R2"});
}

TEST_F(WiringCanvasEditingTests, DragThatEndsWhereItBeganEmitsNothing)
{
    startDrag(view(-8, 0), view(-8, 4));
    releaseAt(view(-8, 0));

    drag(view(8, 0), view(8, 3));

    ASSERT_EQ(emitted<MoveElements>().size(), 1U);
    EXPECT_EQ(emitted<MoveElements>().front().element_ids, std::vector<std::string>{"R2"});
}

TEST_F(WiringCanvasEditingTests, DragWhileAWireIsDrawnMovesNothing)
{
    click(emptyPlace);
    drag(view(-8, 0), view(-8, 4));
    press(Qt::Key_Escape);

    drag(view(8, 0), view(8, 3));

    ASSERT_EQ(emitted<MoveElements>().size(), 1U);
    EXPECT_EQ(emitted<MoveElements>().front().element_ids, std::vector<std::string>{"R2"});
}

TEST_F(WiringCanvasEditingTests, DeleteKeyNamesEverySelectedElement)
{
    controlClickAt(canvas.toView(firstBody));
    controlClickAt(canvas.toView(wireMiddle));

    press(Qt::Key_Delete);

    ASSERT_EQ(commands.size(), 1U);
    ASSERT_EQ(emitted<DeleteElements>().size(), 1U);
    EXPECT_EQ(idsOf(emitted<DeleteElements>().front().element_ids), (Ids{"R1", "W1"}));
}

TEST_F(WiringCanvasEditingTests, DeleteKeyWithoutASelectionEmitsNothing)
{
    press(Qt::Key_Delete);
    const auto withoutSelection = commands.size();
    click(firstBody);

    press(Qt::Key_Delete);

    EXPECT_EQ(withoutSelection, 0U);
    EXPECT_EQ(commands.size(), 1U);
}

TEST_F(WiringCanvasEditingTests, DoubleClickOnABodyAsksToEditIt)
{
    doubleClick(firstBody);

    EXPECT_EQ(edited, std::vector<std::string>{"R1"});
    EXPECT_TRUE(commands.empty());
}

TEST_F(WiringCanvasEditingTests, ComponentWithoutParametersIsNotEdited)
{
    doubleClick(bodyWithoutParameters);

    doubleClick(secondBody);

    EXPECT_EQ(edited, std::vector<std::string>{"R2"});
}

TEST_F(WiringCanvasEditingTests, DoubleClickOnABodyStillFinishesAWire)
{
    click(emptyPlace);
    doubleClick(firstBody);

    doubleClick(secondBody);

    EXPECT_EQ(emitted<AddWire>().size(), 1U);
    EXPECT_EQ(edited, std::vector<std::string>{"R2"});
}

}
