#include "GestureFixture.hpp"

#include <QEvent>
#include <QEventLoop>
#include <QToolTip>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <chrono>
#include <map>
#include <ostream>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {

using ::testing::HasSubstr;
using ::testing::Not;
using zener::contracts::Component;
using zener::contracts::Point;
using zener::contracts::SetSwitch;
using zener::contracts::SimulationState;
using zener::session::Overload;
using zener::session::SimulationView;
using zener::ui::SchematicCanvas;
using zener::ui::samples::GestureFixture;
using zener::ui::samples::gridPoint;

using Ids = std::set<std::string>;

const Point switchBody = gridPoint(-8, 0);
const Point secondSwitchBody = gridPoint(8, 0);
const Point resistorBody = gridPoint(0, -10);
const Point ledBody = gridPoint(0, 8);
const Point emptyPlace = gridPoint(0, -4);

Component part(std::string id, std::string libraryId, Point position, std::map<std::string, double> parameters = {})
{
    return {.id = id,
            .library_id = std::move(libraryId),
            .reference = std::move(id),
            .position = position,
            .parameters = std::move(parameters),
            .pins = {{.name = "1", .position = {position.x - gridPoint(2, 0).x, position.y}},
                     {.name = "2", .position = {position.x + gridPoint(2, 0).x, position.y}}}};
}

SimulationView viewOf(SimulationState state, bool closed = false, double brightness = 0)
{
    return {.state = state,
            .switchClosed = {{"S1", closed}, {"S2", false}},
            .brightness = {{"D1", brightness}}};
}

class WiringCanvasSimulationTests : public GestureFixture {
protected:
    void SetUp() override
    {
        GestureFixture::SetUp();
        QObject::connect(&canvas, &SchematicCanvas::editRequested,
                         [this](const std::string& id) { edited.push_back(id); });
        canvas.setCircuit({.components = {part("S1", "switch", switchBody), part("S2", "switch", secondSwitchBody),
                                          part("R1", "resistor", resistorBody, {{"resistance", 1000.0}}),
                                          part("D1", "led", ledBody)}},
                          {.componentPins = {{0, 1}, {2, 3}, {4, 5}, {6, 7}}});
    }

    void TearDown() override
    {
        QToolTip::hideText();
        waitUntilToolTipHides();
        GestureFixture::TearDown();
    }

    static void waitUntilToolTipHides()
    {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(600);
        while (QToolTip::isVisible() && std::chrono::steady_clock::now() < deadline) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    void show(SimulationState state, bool closed = false, double brightness = 0)
    {
        canvas.setSimulation(viewOf(state, closed, brightness));
    }

    std::map<std::string, bool> switched() const
    {
        std::map<std::string, bool> requests;
        for (const auto& command : emitted<SetSwitch>()) {
            requests.emplace(command.component_id, command.closed);
        }
        return requests;
    }

    std::vector<std::string> edited;
};

TEST_F(WiringCanvasSimulationTests, OpenAndClosedSwitchLookDifferent)
{
    show(SimulationState::Stopped, false);
    const auto open = image();

    show(SimulationState::Stopped, true);

    EXPECT_NE(image(), open);
}

TEST_F(WiringCanvasSimulationTests, SwitchWithoutSimulationDataIsDrawnOpen)
{
    const auto initial = image();

    show(SimulationState::Stopped, false);

    EXPECT_EQ(image(), initial);
}

TEST_F(WiringCanvasSimulationTests, LedLooksMoreLitAsItsBrightnessGrows)
{
    std::vector<double> warmth;

    for (const double brightness : {0.0, 0.25, 1.0}) {
        show(SimulationState::Running, false, brightness);
        const auto color = image().pixelColor((canvas.toView(ledBody) + QPointF(-3, 2)).toPoint());
        warmth.push_back(color.redF() - color.blueF());
    }

    EXPECT_LT(warmth[0] + 0.02, warmth[1]);
    EXPECT_LT(warmth[1] + 0.02, warmth[2]);
}

struct ActiveCase {
    std::string name;
    SimulationState state;
};

void PrintTo(const ActiveCase& active, std::ostream* output)
{
    *output << active.name;
}

class ActiveCanvasTests : public WiringCanvasSimulationTests, public ::testing::WithParamInterface<ActiveCase> {};

TEST_P(ActiveCanvasTests, ClickOnAnOpenSwitchClosesOnlyThatSwitch)
{
    show(GetParam().state, false);

    click(switchBody);

    EXPECT_EQ(commands.size(), 1U);
    EXPECT_EQ(switched(), (std::map<std::string, bool>{{"S1", true}}));
}

TEST_P(ActiveCanvasTests, ClickOnAClosedSwitchOpensIt)
{
    show(GetParam().state, true);

    click(switchBody);

    EXPECT_EQ(switched(), (std::map<std::string, bool>{{"S1", false}}));
}

TEST_P(ActiveCanvasTests, EditingGesturesEmitNothing)
{
    show(GetParam().state);

    click(resistorBody);
    drag(canvas.toView(resistorBody), canvas.toView(gridPoint(4, -10)));
    press(Qt::Key_Delete);
    doubleClick(resistorBody);
    click(emptyPlace);
    click(gridPoint(-10, 0));

    EXPECT_TRUE(commands.empty());
    EXPECT_TRUE(edited.empty());
}

TEST_P(ActiveCanvasTests, StartingARunCancelsAPlacementInProgress)
{
    canvas.startPlacement("resistor");

    show(GetParam().state);
    click(emptyPlace);

    EXPECT_TRUE(commands.empty());
}

TEST_P(ActiveCanvasTests, StartingARunCancelsAWireInProgress)
{
    click(emptyPlace);

    show(GetParam().state);
    show(SimulationState::Stopped);
    click(gridPoint(2, -10));

    EXPECT_TRUE(commands.empty());
}

TEST_P(ActiveCanvasTests, StartingARunCancelsADragInProgress)
{
    startDrag(canvas.toView(resistorBody), canvas.toView(gridPoint(4, -10)));

    show(GetParam().state);
    show(SimulationState::Stopped);
    releaseAt(canvas.toView(gridPoint(4, -10)));

    EXPECT_TRUE(commands.empty());
}

INSTANTIATE_TEST_SUITE_P(ActiveStates, ActiveCanvasTests,
                         ::testing::Values(ActiveCase{"Running", SimulationState::Running},
                                           ActiveCase{"Paused", SimulationState::Paused}),
                         [](const auto& tested) { return tested.param.name; });

TEST_F(WiringCanvasSimulationTests, ClickOnASwitchWhileStoppedOnlySelectsIt)
{
    show(SimulationState::Stopped);

    click(switchBody);

    EXPECT_TRUE(commands.empty());
    EXPECT_EQ(canvas.selection(), (Ids{"S1"}));
}

TEST_F(WiringCanvasSimulationTests, SpaceBeforeARunOpensAClosedSelectedSwitch)
{
    show(SimulationState::Stopped, true);
    click(switchBody);

    press(Qt::Key_Space);

    EXPECT_EQ(switched(), (std::map<std::string, bool>{{"S1", false}}));
}

TEST_F(WiringCanvasSimulationTests, SpaceDuringARunOperatesASwitchSelectedBefore)
{
    click(switchBody);
    show(SimulationState::Running, false);

    press(Qt::Key_Space);

    EXPECT_EQ(switched(), (std::map<std::string, bool>{{"S1", true}}));
}

TEST_F(WiringCanvasSimulationTests, SpaceOperatesOnlyTheSwitchesOfTheSelection)
{
    show(SimulationState::Stopped, true);
    controlClickAt(canvas.toView(switchBody));
    controlClickAt(canvas.toView(secondSwitchBody));
    controlClickAt(canvas.toView(resistorBody));

    press(Qt::Key_Space);

    EXPECT_EQ(commands.size(), 2U);
    EXPECT_EQ(switched(), (std::map<std::string, bool>{{"S1", false}, {"S2", true}}));
}

TEST_F(WiringCanvasSimulationTests, EditingWorksAgainAfterStop)
{
    show(SimulationState::Running);
    show(SimulationState::Stopped);

    click(resistorBody);
    press(Qt::Key_Delete);

    EXPECT_EQ(emitted<zener::contracts::DeleteElements>().size(), 1U);
}

TEST_F(WiringCanvasSimulationTests, OverloadedResistorIsMarkedInGrayscaleAndDescribesLimitNeutrally)
{
    const auto baselineGray = image().convertToFormat(QImage::Format_Grayscale8);
    const Overload overload{.componentId = "R1",
                            .name = "power",
                            .quantity = "power",
                            .maximum = 0.25,
                            .highest = 0.5,
                            .firstTime = 0.01};

    canvas.setOverloads({overload});
    const auto markedGray = image().convertToFormat(QImage::Format_Grayscale8);
    const auto text = canvas.overloadText("R1").toStdString();
    const auto lower = canvas.overloadText("R1").toLower().toStdString();

    EXPECT_NE(markedGray, baselineGray);
    EXPECT_THAT(text, HasSubstr("500 mW"));
    EXPECT_THAT(text, HasSubstr("250 mW"));
    EXPECT_THAT(lower, HasSubstr("exceeded"));
    EXPECT_THAT(lower, Not(HasSubstr("destroyed")));
    EXPECT_THAT(lower, Not(HasSubstr("burned")));
    EXPECT_THAT(lower, Not(HasSubstr("damaged")));
}

TEST_F(WiringCanvasSimulationTests, ClearingOverloadsRemovesTheMarkFromTheCanvas)
{
    const auto baseline = image();
    canvas.setOverloads({{.componentId = "R1", .name = "power", .quantity = "power", .maximum = 0.25, .highest = 0.5}});
    const auto marked = image();

    canvas.setOverloads({});

    EXPECT_NE(marked, baseline);
    EXPECT_EQ(image(), baseline);
    EXPECT_TRUE(canvas.overloadText("R1").isEmpty());
}

TEST_F(WiringCanvasSimulationTests, OverloadForDeletedComponentIsIgnored)
{
    canvas.setOverloads({{.componentId = "R1", .name = "power", .quantity = "power", .maximum = 0.25, .highest = 0.5}});
    const auto withExistingOnly = image();

    canvas.setOverloads(
        {{.componentId = "R1", .name = "power", .quantity = "power", .maximum = 0.25, .highest = 0.5},
         {.componentId = "R99", .name = "power", .quantity = "power", .maximum = 0.25, .highest = 0.5}});

    EXPECT_FALSE(canvas.overloadText("R1").isEmpty());
    EXPECT_TRUE(canvas.overloadText("R99").isEmpty());
    EXPECT_EQ(image(), withExistingOnly);
}

TEST_F(WiringCanvasSimulationTests, RestingTooltipRefreshesVisibleTextWhenOverloadGrows)
{
    canvas.show();
    canvas.setOverloads({{.componentId = "R1", .name = "power", .quantity = "power", .maximum = 0.25, .highest = 0.5}});
    moveTo(resistorBody);
    QToolTip::showText(canvas.mapToGlobal(canvas.toView(resistorBody).toPoint()), canvas.toolTip(), &canvas);
    ASSERT_TRUE(QToolTip::isVisible());

    canvas.setOverloads(
        {{.componentId = "R1", .name = "power", .quantity = "power", .maximum = 0.25, .highest = 0.75}});

    EXPECT_THAT(canvas.toolTip().toStdString(), HasSubstr("750 mW"));
    EXPECT_TRUE(QToolTip::isVisible());
    EXPECT_THAT(QToolTip::text().toStdString(), HasSubstr("750 mW"));
}

TEST_F(WiringCanvasSimulationTests, RestingTooltipHidesWhenOverloadsClear)
{
    canvas.show();
    QCoreApplication::processEvents();
    canvas.setOverloads({{.componentId = "R1", .name = "power", .quantity = "power", .maximum = 0.25, .highest = 0.5}});
    moveTo(resistorBody);
    QToolTip::showText(canvas.mapToGlobal(canvas.toView(resistorBody).toPoint()), canvas.toolTip(), &canvas);
    ASSERT_TRUE(QToolTip::isVisible());

    canvas.setOverloads({});
    waitUntilToolTipHides();

    EXPECT_TRUE(canvas.toolTip().isEmpty());
    EXPECT_FALSE(QToolTip::isVisible());
}

TEST_F(WiringCanvasSimulationTests, OverloadUpdateDoesNotShowTooltipWhenNotAlreadyVisible)
{
    canvas.show();
    moveTo(resistorBody);
    QToolTip::hideText();

    canvas.setOverloads({{.componentId = "R1", .name = "power", .quantity = "power", .maximum = 0.25, .highest = 0.5}});

    EXPECT_THAT(canvas.toolTip().toStdString(), HasSubstr("500 mW"));
    EXPECT_FALSE(QToolTip::isVisible());
}

TEST_F(WiringCanvasSimulationTests, OverloadUpdateDoesNotHijackTooltipAfterPointerLeavesCanvas)
{
    canvas.show();
    canvas.setOverloads({{.componentId = "R1", .name = "power", .quantity = "power", .maximum = 0.25, .highest = 0.5}});
    moveTo(resistorBody);
    QEvent leave(QEvent::Leave);
    QCoreApplication::sendEvent(&canvas, &leave);
    QToolTip::showText(QPoint(0, 0), "Other widget");
    ASSERT_TRUE(QToolTip::isVisible());

    canvas.setOverloads(
        {{.componentId = "R1", .name = "power", .quantity = "power", .maximum = 0.25, .highest = 0.75}});

    EXPECT_TRUE(QToolTip::isVisible());
    EXPECT_EQ(QToolTip::text(), "Other widget");
}

}
