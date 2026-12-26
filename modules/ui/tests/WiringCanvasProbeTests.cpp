#include "GestureFixture.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <optional>
#include <ostream>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

using ::testing::HasSubstr;
using ::testing::UnorderedElementsAre;
using zener::contracts::Circuit;
using zener::contracts::CircuitNets;
using zener::contracts::Component;
using zener::contracts::ComponentPin;
using zener::contracts::DeleteElements;
using zener::contracts::MoveElements;
using zener::contracts::MoveProbe;
using zener::contracts::PlaceProbe;
using zener::contracts::Point;
using zener::contracts::Probe;
using zener::contracts::SimulationState;
using zener::contracts::Wire;
using zener::session::SimulationView;
using zener::ui::SchematicCanvas;
using zener::ui::samples::GestureFixture;
using zener::ui::samples::gridPoint;

using Ids = std::set<std::string>;
using ProbeKind = SchematicCanvas::ProbeKind;

Component horizontalResistor(std::string id, Point center, std::int64_t rotation = 0)
{
    const auto left = Point{center.x - gridPoint(2, 0).x, center.y};
    const auto right = Point{center.x + gridPoint(2, 0).x, center.y};
    return {.id = id,
            .library_id = "resistor",
            .reference = std::move(id),
            .position = center,
            .rotation = rotation,
            .pins = {{.name = "1", .position = rotation == 180 ? right : left},
                     {.name = "2", .position = rotation == 180 ? left : right}}};
}

Component npnTransistor(std::string id, Point center)
{
    return {.id = id,
            .library_id = "npn",
            .reference = std::move(id),
            .position = center,
            .pins = {{.name = "base", .position = {center.x - gridPoint(2, 0).x, center.y}},
                     {.name = "collector", .position = {center.x + gridPoint(1, 0).x, center.y - gridPoint(0, 2).y}},
                     {.name = "emitter", .position = {center.x + gridPoint(1, 0).x, center.y + gridPoint(0, 2).y}}}};
}

Wire horizontalWire(std::string id, std::int64_t leftColumn, std::int64_t rightColumn, std::int64_t row)
{
    return {.id = std::move(id), .points = {gridPoint(leftColumn, row), gridPoint(rightColumn, row)}};
}

Probe voltageProbe(std::string id, std::string reference, Point position,
                   std::optional<std::string> label = std::nullopt)
{
    return {.id = std::move(id),
            .reference = std::move(reference),
            .label = std::move(label),
            .position = position};
}

Probe currentProbe(std::string id, std::string reference, std::string componentId, std::string pin,
                   std::optional<std::string> label = std::nullopt)
{
    return {.id = std::move(id),
            .reference = std::move(reference),
            .label = std::move(label),
            .target = ComponentPin{.component_id = std::move(componentId), .pin = std::move(pin)}};
}

std::set<std::pair<int, int>> changedOffsetsAround(const QImage& before, const QImage& after, QPoint center)
{
    std::set<std::pair<int, int>> offsets;
    for (int dy = -18; dy <= 18; ++dy) {
        for (int dx = -18; dx <= 18; ++dx) {
            const QPoint pixel = center + QPoint(dx, dy);
            if (before.rect().contains(pixel) && before.pixel(pixel) != after.pixel(pixel)) {
                offsets.emplace(dx, dy);
            }
        }
    }
    return offsets;
}

class WiringCanvasProbeTests : public GestureFixture {
protected:
    void SetUp() override
    {
        GestureFixture::SetUp();
        QObject::connect(&canvas, &SchematicCanvas::editRequested,
                         [this](const std::string& id) { edited.push_back(id); });
        QObject::connect(&canvas, &SchematicCanvas::placementRejected,
                         [this](const QString& message) { rejected.push_back(message); });
    }

    void loadBaseCircuit(std::optional<std::vector<Probe>> probes = std::nullopt,
                         std::vector<std::optional<std::size_t>> probeNets = {})
    {
        Circuit circuit{.components = {horizontalResistor("R1", gridPoint(-4, 0)),
                                       horizontalResistor("R2", gridPoint(0, 0)),
                                       npnTransistor("Q1", gridPoint(8, 0))},
                        .wires = {horizontalWire("W1", -6, 6, -4), horizontalWire("W2", -6, 6, 4)},
                        .probes = std::move(probes)};
        CircuitNets nets{.componentPins = {{0, 1}, {1, 2}, {3, 4, 5}},
                         .wires = {6, 7},
                         .probes = std::move(probeNets)};
        canvas.setCircuit(std::move(circuit), std::move(nets));
    }

    std::set<std::pair<int, int>> arrowMaskForResistorPin(std::int64_t rotation, const std::string& pin,
                                                          Point pinPosition)
    {
        const auto resistor = horizontalResistor("R1", gridPoint(0, 0), rotation);
        canvas.setCircuit({.components = {resistor}}, {.componentPins = {{0, 1}}});
        const auto bare = image();
        canvas.setCircuit({.components = {resistor}, .probes = {{currentProbe("P1", "TP1", "R1", pin)}}},
                          {.componentPins = {{0, 1}}, .probes = {std::nullopt}});
        return changedOffsetsAround(bare, image(), canvas.toView(pinPosition).toPoint());
    }

    void startRun() { canvas.setSimulation(SimulationView{.state = SimulationState::Running}); }

    std::vector<std::string> edited;
    std::vector<QString> rejected;
};

struct InvalidCurrentTargetCase {
    std::string name;
    Point clickPoint;
};

void PrintTo(const InvalidCurrentTargetCase& target, std::ostream* output)
{
    *output << target.name;
}

class InvalidCurrentProbeTargetTests : public WiringCanvasProbeTests,
                                       public ::testing::WithParamInterface<InvalidCurrentTargetCase> {};

TEST_P(InvalidCurrentProbeTargetTests, ClickEmitsNothingAndReportsTwoPinRequirement)
{
    loadBaseCircuit();
    canvas.startProbePlacement(ProbeKind::Current);

    click(GetParam().clickPoint);

    EXPECT_TRUE(commands.empty());
    ASSERT_EQ(rejected.size(), 1U);
    EXPECT_THAT(rejected.front().toLower().toStdString(), HasSubstr("two pins"));
}

INSTANTIATE_TEST_SUITE_P(InvalidTargets, InvalidCurrentProbeTargetTests,
                         ::testing::Values(InvalidCurrentTargetCase{"TransistorPin", gridPoint(6, 0)},
                                           InvalidCurrentTargetCase{"EmptySpace", gridPoint(0, -8)}),
                         [](const auto& tested) { return tested.param.name; });

TEST_F(WiringCanvasProbeTests, VoltageProbeClickDuringRunEmitsPlaceProbeAtClosestGridPoint)
{
    loadBaseCircuit();
    startRun();
    canvas.startProbePlacement(ProbeKind::Voltage);

    clickAt(canvas.toView(gridPoint(2, -4)) + QPointF(3.0, -2.0));

    const auto placed = emitted<PlaceProbe>();
    ASSERT_EQ(placed.size(), 1U);
    EXPECT_EQ(placed.front().reference, "TP1");
    EXPECT_EQ(placed.front().position, gridPoint(2, -4));
    EXPECT_FALSE(placed.front().target.has_value());
}

TEST_F(WiringCanvasProbeTests, CurrentProbeClickOnMeasurablePinEmitsPlaceProbe)
{
    loadBaseCircuit();
    canvas.startProbePlacement(ProbeKind::Current);

    click(gridPoint(2, 0));

    const auto placed = emitted<PlaceProbe>();
    ASSERT_EQ(placed.size(), 1U);
    EXPECT_EQ(placed.front().reference, "TP1");
    EXPECT_FALSE(placed.front().position.has_value());
    EXPECT_EQ(placed.front().target, (ComponentPin{.component_id = "R2", .pin = "2"}));
}

TEST_F(WiringCanvasProbeTests, CurrentProbeOnSharedPinChoosesComponentCloserToClick)
{
    loadBaseCircuit();
    canvas.startProbePlacement(ProbeKind::Current);

    clickAt(canvas.toView(gridPoint(-2, 0)) + QPointF(4.0, 0.0));

    const auto placed = emitted<PlaceProbe>();
    ASSERT_EQ(placed.size(), 1U);
    EXPECT_EQ(placed.front().target, (ComponentPin{.component_id = "R2", .pin = "1"}));
}

TEST_F(WiringCanvasProbeTests, AutomaticReferenceUsesFirstNumberNotShownByAnyProbe)
{
    loadBaseCircuit({{voltageProbe("P1", "TP1", gridPoint(0, -4)),
                      voltageProbe("P2", "TP9", gridPoint(2, -4), "TP2")}},
                    {6, 6});
    canvas.startProbePlacement(ProbeKind::Voltage);

    click(gridPoint(4, -4));

    const auto placed = emitted<PlaceProbe>();
    ASSERT_EQ(placed.size(), 1U);
    EXPECT_EQ(placed.front().reference, "TP3");
}

TEST_F(WiringCanvasProbeTests, EscapeEndsProbePlacement)
{
    loadBaseCircuit();
    canvas.startProbePlacement(ProbeKind::Voltage);

    click(gridPoint(0, -4));
    press(Qt::Key_Escape);
    click(gridPoint(2, -4));

    EXPECT_EQ(emitted<PlaceProbe>().size(), 1U);
}

TEST_F(WiringCanvasProbeTests, ClickOnProbeOverWireSelectsOnlyTheProbe)
{
    loadBaseCircuit({{voltageProbe("P1", "TP1", gridPoint(0, -4))}}, {6});

    click(gridPoint(0, -4));

    EXPECT_EQ(canvas.selection(), Ids{"P1"});
}

TEST_F(WiringCanvasProbeTests, DraggingVoltageProbeDuringRunEmitsMoveProbe)
{
    loadBaseCircuit({{voltageProbe("P1", "TP1", gridPoint(0, -4))}}, {6});
    startRun();

    drag(canvas.toView(gridPoint(0, -4)), canvas.toView(gridPoint(2, 4)));

    const auto moved = emitted<MoveProbe>();
    ASSERT_EQ(moved.size(), 1U);
    EXPECT_EQ(moved.front().probe_id, "P1");
    EXPECT_EQ(moved.front().position, gridPoint(2, 4));
    EXPECT_FALSE(moved.front().target.has_value());
}

TEST_F(WiringCanvasProbeTests, DraggingCurrentProbeToValidPinDuringRunEmitsMoveProbe)
{
    loadBaseCircuit({{currentProbe("P1", "TP1", "R2", "1")}}, {std::nullopt});
    startRun();

    drag(canvas.toView(gridPoint(-2, 0)), canvas.toView(gridPoint(2, 0)));

    const auto moved = emitted<MoveProbe>();
    ASSERT_EQ(moved.size(), 1U);
    EXPECT_EQ(moved.front().probe_id, "P1");
    EXPECT_EQ(moved.front().target, (ComponentPin{.component_id = "R2", .pin = "2"}));
    EXPECT_FALSE(moved.front().position.has_value());
}

TEST_F(WiringCanvasProbeTests, DraggingCurrentProbeOutsideValidPinEmitsNothingAndRestoresPosition)
{
    loadBaseCircuit({{currentProbe("P1", "TP1", "R2", "2")}}, {std::nullopt});
    startRun();
    click(gridPoint(2, 0));
    const auto before = image();

    startDrag(canvas.toView(gridPoint(2, 0)), canvas.toView(gridPoint(0, -8)));
    const auto during = image();
    releaseAt(canvas.toView(gridPoint(0, -8)));

    EXPECT_EQ(canvas.selection(), Ids{"P1"});
    EXPECT_NE(during, before);
    EXPECT_TRUE(commands.empty());
    EXPECT_EQ(image(), before);
}

TEST_F(WiringCanvasProbeTests, EscapeCancelsProbeDrag)
{
    loadBaseCircuit({{voltageProbe("P1", "TP1", gridPoint(0, -4))}}, {6});
    startRun();
    click(gridPoint(0, -4));
    const auto before = image();

    startDrag(canvas.toView(gridPoint(0, -4)), canvas.toView(gridPoint(2, 4)));
    const auto during = image();
    press(Qt::Key_Escape);
    releaseAt(canvas.toView(gridPoint(2, 4)));

    EXPECT_EQ(canvas.selection(), Ids{"P1"});
    EXPECT_NE(during, before);
    EXPECT_TRUE(commands.empty());
    EXPECT_EQ(image(), before);
}

TEST_F(WiringCanvasProbeTests, DraggingSelectedComponentAndProbeWhileStoppedEmitsMoveElements)
{
    loadBaseCircuit({{voltageProbe("P1", "TP1", gridPoint(0, -4))}}, {6});
    click(gridPoint(-4, 0));
    controlClickAt(canvas.toView(gridPoint(0, -4)));

    drag(canvas.toView(gridPoint(-4, 0)), canvas.toView(gridPoint(-2, 0)));

    const auto moved = emitted<MoveElements>();
    ASSERT_EQ(moved.size(), 1U);
    EXPECT_THAT(moved.front().element_ids, UnorderedElementsAre("R1", "P1"));
    EXPECT_EQ(moved.front().offset, gridPoint(2, 0));
}

TEST_F(WiringCanvasProbeTests, DeleteDuringRunWithMixedSelectionDeletesOnlyTheProbe)
{
    loadBaseCircuit({{voltageProbe("P1", "TP1", gridPoint(0, -4))}}, {6});
    click(gridPoint(-4, 0));
    controlClickAt(canvas.toView(gridPoint(0, -4)));
    startRun();

    press(Qt::Key_Delete);

    const auto deleted = emitted<DeleteElements>();
    ASSERT_EQ(deleted.size(), 1U);
    EXPECT_THAT(deleted.front().element_ids, UnorderedElementsAre("P1"));
}

TEST_F(WiringCanvasProbeTests, DoubleClickOnProbeDuringRunRequestsEdit)
{
    loadBaseCircuit({{voltageProbe("P1", "TP1", gridPoint(0, -4))}}, {6});
    startRun();

    doubleClick(gridPoint(0, -4));

    EXPECT_EQ(edited, (std::vector<std::string>{"P1"}));
}

TEST_F(WiringCanvasProbeTests, VoltageAndCurrentProbesRenderDifferentShapes)
{
    loadBaseCircuit({{voltageProbe("P1", "TP1", gridPoint(2, 0))}}, {2});
    const auto voltage = image();

    loadBaseCircuit({{currentProbe("P1", "TP1", "R2", "2")}}, {std::nullopt});

    EXPECT_NE(image(), voltage);
}

TEST_F(WiringCanvasProbeTests, ProbeShowsCustomLabelInsteadOfReference)
{
    loadBaseCircuit({{currentProbe("P1", "TP1", "R2", "2")}}, {std::nullopt});
    const auto withReference = image();

    loadBaseCircuit({{currentProbe("P1", "TP1", "R2", "2", "I_out")}}, {std::nullopt});

    EXPECT_NE(image(), withReference);
}

TEST_F(WiringCanvasProbeTests, CurrentProbeArrowPointsIntoResistorOnBothPins)
{
    const auto pinOneMask = arrowMaskForResistorPin(0, "1", gridPoint(-2, 0));

    const auto pinTwoMask = arrowMaskForResistorPin(0, "2", gridPoint(2, 0));
    const auto flippedPinTwoMask = arrowMaskForResistorPin(180, "2", gridPoint(-2, 0));

    EXPECT_FALSE(pinOneMask.empty());
    EXPECT_NE(pinOneMask, pinTwoMask);
    EXPECT_EQ(pinOneMask, flippedPinTwoMask);
}

TEST_F(WiringCanvasProbeTests, VoltageProbeColorFollowsItsNet)
{
    loadBaseCircuit({{voltageProbe("P1", "TP1", gridPoint(0, -4))}}, {6});
    const auto netSix = image();

    loadBaseCircuit({{voltageProbe("P1", "TP1", gridPoint(0, -4))}}, {7});

    EXPECT_NE(image(), netSix);
}

TEST_F(WiringCanvasProbeTests, LooseVoltageProbeLooksDifferentFromConnectedProbe)
{
    loadBaseCircuit({{voltageProbe("P1", "TP1", gridPoint(0, -4))}}, {6});
    const auto connected = image();

    loadBaseCircuit({{voltageProbe("P1", "TP1", gridPoint(0, -4))}}, {std::nullopt});

    EXPECT_NE(image(), connected);
}

}
