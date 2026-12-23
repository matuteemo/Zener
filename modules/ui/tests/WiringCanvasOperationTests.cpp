#include "GestureFixture.hpp"

#include <QFocusEvent>

#include <gtest/gtest.h>

#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

namespace {

using zener::contracts::Command;
using zener::contracts::Component;
using zener::contracts::Pin;
using zener::contracts::Point;
using zener::contracts::SetSwitch;
using zener::contracts::SetWiper;
using zener::contracts::SimulationState;
using zener::session::SimulationView;
using zener::ui::SchematicCanvas;
using zener::ui::samples::GestureFixture;
using zener::ui::samples::gridPoint;

const Point buttonBody = gridPoint(-8, 0);
const Point potentiometerBody = gridPoint(4, 0);
const Point emptyPlace = gridPoint(-8, 8);

Point turned(std::int64_t column, std::int64_t row, std::int64_t rotation)
{
    for (std::int64_t angle = 0; angle < rotation; angle += 90) {
        const auto previousColumn = column;
        column = -row;
        row = previousColumn;
    }
    return gridPoint(4 + column, row);
}

Component potentiometer(std::int64_t rotation)
{
    return {.id = "RV1",
            .library_id = "potentiometer",
            .reference = "RV1",
            .position = potentiometerBody,
            .rotation = rotation,
            .pins = {{.name = "1", .position = turned(-2, 0, rotation)},
                     {.name = "wiper", .position = turned(0, -2, rotation)},
                     {.name = "2", .position = turned(2, 0, rotation)}}};
}

Component pushButton()
{
    return {.id = "S1",
            .library_id = "push_button",
            .reference = "S1",
            .position = buttonBody,
            .pins = {{.name = "1", .position = gridPoint(-10, 0)}, {.name = "2", .position = gridPoint(-6, 0)}}};
}

class WiringCanvasOperationTests : public GestureFixture {
protected:
    void SetUp() override
    {
        GestureFixture::SetUp();
        turnPotentiometer(0);
        QObject::connect(&canvas, &SchematicCanvas::commandReady, [this](const Command& command) { obey(command); });
    }

    void turnPotentiometer(std::int64_t rotation)
    {
        canvas.setCircuit({.components = {pushButton(), potentiometer(rotation)}},
                          {.componentPins = {{0, 1}, {2, 3, 4}}});
    }

    void show(SimulationState state, double position = 0.5)
    {
        view.state = state;
        view.wiperPosition["RV1"] = position;
        canvas.setSimulation(view);
    }

    void obey(const Command& command)
    {
        if (const auto* chosen = std::get_if<SetSwitch>(&command)) {
            view.switchClosed[chosen->component_id] = chosen->closed;
        }
        if (const auto* chosen = std::get_if<SetWiper>(&command)) {
            view.wiperPosition[chosen->component_id] = chosen->position;
        }
        canvas.setSimulation(view);
    }

    void sendKey(QEvent::Type type, Qt::Key key, bool isRepeated = false)
    {
        QKeyEvent event(type, key, Qt::NoModifier, QString(), isRepeated);
        QCoreApplication::sendEvent(&canvas, &event);
    }

    void loseFocus()
    {
        QFocusEvent event(QEvent::FocusOut);
        QCoreApplication::sendEvent(&canvas, &event);
    }

    std::vector<bool> buttonStates() const
    {
        std::vector<bool> states;
        for (const auto& command : emitted<SetSwitch>()) {
            states.push_back(command.closed);
        }
        return states;
    }

    std::vector<double> positions() const
    {
        std::vector<double> found;
        for (const auto& command : emitted<SetWiper>()) {
            found.push_back(command.position);
        }
        return found;
    }

    SimulationView view{.switchClosed = {{"S1", false}}, .wiperPosition = {{"RV1", 0.5}}};
};

struct ReleaseCase {
    std::string name;
    SimulationState state;
    Point release;
};

void PrintTo(const ReleaseCase& tested, std::ostream* output)
{
    *output << tested.name;
}

class PushButtonCanvasTests : public WiringCanvasOperationTests, public ::testing::WithParamInterface<ReleaseCase> {};

TEST_P(PushButtonCanvasTests, ButtonIsClosedOnlyWhileItIsHeld)
{
    show(GetParam().state);

    startDrag(canvas.toView(buttonBody), canvas.toView(GetParam().release));
    const auto whileHeld = buttonStates();
    releaseAt(canvas.toView(GetParam().release));

    EXPECT_EQ(whileHeld, (std::vector<bool>{true}));
    EXPECT_EQ(buttonStates(), (std::vector<bool>{true, false}));
    EXPECT_EQ(commands.size(), 2U);
}

INSTANTIATE_TEST_SUITE_P(
    EveryRelease, PushButtonCanvasTests,
    ::testing::Values(ReleaseCase{"RunningInside", SimulationState::Running, buttonBody},
                      ReleaseCase{"RunningOutside", SimulationState::Running, emptyPlace},
                      ReleaseCase{"PausedInside", SimulationState::Paused, buttonBody},
                      ReleaseCase{"PausedOutside", SimulationState::Paused, emptyPlace}),
    [](const auto& tested) { return tested.param.name; });

TEST_F(WiringCanvasOperationTests, SpaceHeldClosesTheSelectedButtonOnce)
{
    click(buttonBody);
    show(SimulationState::Running);

    sendKey(QEvent::KeyPress, Qt::Key_Space);
    sendKey(QEvent::KeyRelease, Qt::Key_Space, true);
    sendKey(QEvent::KeyPress, Qt::Key_Space, true);
    const auto whileHeld = buttonStates();
    sendKey(QEvent::KeyRelease, Qt::Key_Space);

    EXPECT_EQ(whileHeld, (std::vector<bool>{true}));
    EXPECT_EQ(buttonStates(), (std::vector<bool>{true, false}));
}

TEST_F(WiringCanvasOperationTests, MouseReleaseKeepsAButtonHeldWithSpace)
{
    click(buttonBody);
    show(SimulationState::Running);

    sendKey(QEvent::KeyPress, Qt::Key_Space);
    click(emptyPlace);
    const auto afterTheMouse = buttonStates();
    sendKey(QEvent::KeyRelease, Qt::Key_Space);

    EXPECT_EQ(afterTheMouse, (std::vector<bool>{true}));
    EXPECT_EQ(buttonStates(), (std::vector<bool>{true, false}));
}

TEST_F(WiringCanvasOperationTests, SpaceReleaseKeepsAButtonHeldWithTheMouse)
{
    show(SimulationState::Running);

    startDrag(canvas.toView(buttonBody), canvas.toView(buttonBody));
    sendKey(QEvent::KeyRelease, Qt::Key_Space);
    const auto afterSpace = buttonStates();
    releaseAt(canvas.toView(buttonBody));

    EXPECT_EQ(afterSpace, (std::vector<bool>{true}));
    EXPECT_EQ(buttonStates(), (std::vector<bool>{true, false}));
}

TEST_F(WiringCanvasOperationTests, ButtonHeldTwiceOpensWithTheLastRelease)
{
    click(buttonBody);
    show(SimulationState::Running);

    sendKey(QEvent::KeyPress, Qt::Key_Space);
    startDrag(canvas.toView(buttonBody), canvas.toView(buttonBody));
    sendKey(QEvent::KeyRelease, Qt::Key_Space);
    const auto afterSpace = buttonStates();
    releaseAt(canvas.toView(buttonBody));

    EXPECT_EQ(afterSpace, (std::vector<bool>{true}));
    EXPECT_EQ(buttonStates(), (std::vector<bool>{true, false}));
}

TEST_F(WiringCanvasOperationTests, LostFocusOpensAHeldButton)
{
    show(SimulationState::Running);
    startDrag(canvas.toView(buttonBody), canvas.toView(buttonBody));

    loseFocus();

    EXPECT_EQ(buttonStates(), (std::vector<bool>{true, false}));
}

TEST_F(WiringCanvasOperationTests, EndOfTheRunOpensAHeldButton)
{
    show(SimulationState::Running);
    startDrag(canvas.toView(buttonBody), canvas.toView(buttonBody));

    view.state = SimulationState::Stopped;
    canvas.setSimulation(view);
    releaseAt(canvas.toView(buttonBody));

    EXPECT_EQ(buttonStates(), (std::vector<bool>{true, false}));
}

TEST_F(WiringCanvasOperationTests, ClickOnAStoppedButtonOnlySelectsIt)
{
    show(SimulationState::Stopped);

    click(buttonBody);

    EXPECT_TRUE(commands.empty());
    EXPECT_TRUE(canvas.selection().contains("S1"));
}

TEST_F(WiringCanvasOperationTests, PressedButtonLooksDifferent)
{
    show(SimulationState::Running);
    const auto open = image();
    view.switchClosed["S1"] = true;

    canvas.setSimulation(view);

    EXPECT_NE(image(), open);
}

TEST_F(WiringCanvasOperationTests, EachWiperPositionLooksDifferent)
{
    show(SimulationState::Running, 0.0);
    const auto first = image();
    show(SimulationState::Running, 0.5);
    const auto center = image();

    show(SimulationState::Running, 1.0);

    EXPECT_NE(first, center);
    EXPECT_NE(image(), center);
    EXPECT_NE(image(), first);
}

class PotentiometerCanvasTests : public WiringCanvasOperationTests,
                                 public ::testing::WithParamInterface<std::int64_t> {};

TEST_P(PotentiometerCanvasTests, DragToTheLastPinMovesTheWiperToItsEnd)
{
    turnPotentiometer(GetParam());
    show(SimulationState::Running);

    drag(canvas.toView(potentiometerBody), canvas.toView(turned(2, 0, GetParam())));

    ASSERT_FALSE(positions().empty());
    EXPECT_NEAR(positions().back(), 1.0, 1e-9);
    EXPECT_EQ(commands.size(), positions().size());
}

TEST_P(PotentiometerCanvasTests, DragBeyondTheFirstPinStopsAtTheStart)
{
    turnPotentiometer(GetParam());
    show(SimulationState::Running);

    drag(canvas.toView(potentiometerBody), canvas.toView(turned(-6, 0, GetParam())));

    ASSERT_FALSE(positions().empty());
    EXPECT_NEAR(positions().back(), 0.0, 1e-9);
}

INSTANTIATE_TEST_SUITE_P(EveryRotation, PotentiometerCanvasTests, ::testing::Values(0, 90, 180, 270));

TEST_F(WiringCanvasOperationTests, WiperFollowsTheMouseDuringTheDrag)
{
    show(SimulationState::Running);

    startDrag(canvas.toView(potentiometerBody), canvas.toView(gridPoint(5, 0)));

    ASSERT_FALSE(positions().empty());
    EXPECT_NEAR(positions().back(), 0.75, 1e-9);
}

TEST_F(WiringCanvasOperationTests, DragWhileStoppedMovesThePotentiometerAndNotItsWiper)
{
    show(SimulationState::Stopped);

    drag(canvas.toView(potentiometerBody), canvas.toView(gridPoint(6, 0)));

    EXPECT_TRUE(positions().empty());
    EXPECT_EQ(emitted<zener::contracts::MoveElements>().size(), 1U);
}

struct StateCase {
    std::string name;
    SimulationState state;
};

void PrintTo(const StateCase& tested, std::ostream* output)
{
    *output << tested.name;
}

class WiperKeyCanvasTests : public WiringCanvasOperationTests, public ::testing::WithParamInterface<StateCase> {};

TEST_P(WiperKeyCanvasTests, ArrowsMoveTheSelectedWiperStepByStep)
{
    click(potentiometerBody);
    show(GetParam().state);

    press(Qt::Key_Up);
    press(Qt::Key_Down);
    press(Qt::Key_Down);

    const auto found = positions();
    ASSERT_EQ(found.size(), 3U);
    EXPECT_NEAR(found[0], 0.55, 1e-9);
    EXPECT_NEAR(found[1], 0.5, 1e-9);
    EXPECT_NEAR(found[2], 0.45, 1e-9);
}

INSTANTIATE_TEST_SUITE_P(EveryState, WiperKeyCanvasTests,
                         ::testing::Values(StateCase{"Stopped", SimulationState::Stopped},
                                           StateCase{"Running", SimulationState::Running},
                                           StateCase{"Paused", SimulationState::Paused}),
                         [](const auto& tested) { return tested.param.name; });

TEST_F(WiringCanvasOperationTests, SideArrowsAlsoMoveTheWiper)
{
    click(potentiometerBody);

    press(Qt::Key_Right);
    press(Qt::Key_Left);
    press(Qt::Key_Left);

    const auto found = positions();
    ASSERT_EQ(found.size(), 3U);
    EXPECT_NEAR(found[0], 0.55, 1e-9);
    EXPECT_NEAR(found[2], 0.45, 1e-9);
}

TEST_F(WiringCanvasOperationTests, ArrowAtTheEndOfTheTravelEmitsNothing)
{
    click(potentiometerBody);
    show(SimulationState::Running, 1.0);

    press(Qt::Key_Up);

    EXPECT_TRUE(commands.empty());
}

TEST_F(WiringCanvasOperationTests, ArrowsWithoutASelectedPotentiometerEmitNothing)
{
    click(buttonBody);

    press(Qt::Key_Up);

    EXPECT_TRUE(commands.empty());
}

}
