#include "GestureFixture.hpp"

#include <QLineF>

#include <gtest/gtest.h>

namespace {

using zener::contracts::PlaceComponent;
using zener::ui::samples::GestureFixture;
using zener::ui::samples::gridPoint;

constexpr double pixelTolerance = 1e-6;
constexpr int moreStepsThanTheLimit = 100;

class WiringCanvasViewTests : public GestureFixture {
protected:
    double pixelsPerGridStep() const
    {
        return QLineF(canvas.toView(gridPoint(0, 0)), canvas.toView(gridPoint(1, 0))).length();
    }
};

TEST_F(WiringCanvasViewTests, WheelZoomsAroundTheMouse)
{
    const auto initialStep = pixelsPerGridStep();
    const auto mouse = canvas.toView(gridPoint(7, -3));

    turnWheel(mouse, 1);

    EXPECT_GT(pixelsPerGridStep(), initialStep);
    EXPECT_NEAR(canvas.toView(gridPoint(7, -3)).x(), mouse.x(), pixelTolerance);
    EXPECT_NEAR(canvas.toView(gridPoint(7, -3)).y(), mouse.y(), pixelTolerance);
}

TEST_F(WiringCanvasViewTests, ZoomStopsAtItsLimits)
{
    const auto initialStep = pixelsPerGridStep();
    const auto mouse = canvas.toView(gridPoint(0, 0));

    turnWheel(mouse, moreStepsThanTheLimit);
    const auto largestStep = pixelsPerGridStep();
    turnWheel(mouse, -2 * moreStepsThanTheLimit);

    EXPECT_NEAR(largestStep, initialStep * 4, pixelTolerance);
    EXPECT_NEAR(pixelsPerGridStep(), initialStep / 4, pixelTolerance);
}

TEST_F(WiringCanvasViewTests, MiddleButtonDragMovesTheViewWithTheMouse)
{
    const auto before = canvas.toView(gridPoint(2, 2));

    drag({300, 300}, {345, 260}, Qt::MiddleButton);

    EXPECT_NEAR(canvas.toView(gridPoint(2, 2)).x(), before.x() + 45, pixelTolerance);
    EXPECT_NEAR(canvas.toView(gridPoint(2, 2)).y(), before.y() - 40, pixelTolerance);
    EXPECT_TRUE(commands.empty());
}

TEST_F(WiringCanvasViewTests, PlacementFollowsTheZoomAndTheMovement)
{
    const auto initialPosition = canvas.toView(gridPoint(4, 1));
    turnWheel({500, 200}, 2);
    drag({300, 300}, {345, 260}, Qt::MiddleButton);
    canvas.startPlacement("resistor");

    clickAt(canvas.toView(gridPoint(4, 1)));

    EXPECT_NE(canvas.toView(gridPoint(4, 1)), initialPosition);
    ASSERT_EQ(emitted<PlaceComponent>().size(), 1U);
    EXPECT_EQ(emitted<PlaceComponent>().front().position, gridPoint(4, 1));
}

TEST_F(WiringCanvasViewTests, DrawingFollowsTheZoomAndTheMovement)
{
    const auto initialPosition = canvas.toView(gridPoint(3, 0));
    turnWheel({500, 200}, 2);
    drag({300, 300}, {345, 260}, Qt::MiddleButton);
    const auto empty = image();

    canvas.setCircuit({.components = {}, .wires = {{.points = {gridPoint(0, 0), gridPoint(5, 0)}}}},
                      {.componentPins = {}, .wires = {0}});

    const auto onTheWire = canvas.toView(gridPoint(3, 0)).toPoint();
    EXPECT_NE(canvas.toView(gridPoint(3, 0)), initialPosition);
    EXPECT_NE(image().pixel(onTheWire), empty.pixel(onTheWire));
}

}
