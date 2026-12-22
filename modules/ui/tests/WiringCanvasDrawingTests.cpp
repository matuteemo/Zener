#include "CanvasFixture.hpp"

#include <QImage>
#include <QPainter>

#include <gtest/gtest.h>

#include <cstddef>
#include <ostream>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

using zener::contracts::Circuit;
using zener::contracts::CircuitNets;
using zener::contracts::Component;
using zener::contracts::PlaceComponent;
using zener::contracts::Point;
using zener::contracts::Wire;
using zener::ui::samples::CanvasFixture;
using zener::ui::samples::gridPoint;

Component horizontalResistor(Point left, Point right)
{
    return {.library_id = "resistor",
            .reference = "R1",
            .position = {(left.x + right.x) / 2, left.y},
            .pins = {{.name = "1", .position = left}, {.name = "2", .position = right}}};
}

Component verticalResistor(Point top, Point bottom)
{
    return {.library_id = "resistor",
            .reference = "R1",
            .position = {top.x, (top.y + bottom.y) / 2},
            .rotation = 90,
            .pins = {{.name = "1", .position = top}, {.name = "2", .position = bottom}}};
}

Component groundAt(Point position)
{
    return {.library_id = "ground",
            .reference = "GND1",
            .position = position,
            .pins = {{.name = "gnd", .position = position}}};
}

Wire rowWire(std::int64_t row)
{
    return {.points = {gridPoint(-6, row), gridPoint(6, row)}};
}

class WiringCanvasDrawingTests : public CanvasFixture {
protected:
    QImage image() const
    {
        QImage drawn(canvas.size(), QImage::Format_RGB32);
        drawn.fill(Qt::black);
        QPainter painter(&drawn);
        canvas.draw(painter);
        return drawn;
    }

    QRgb colorAt(const QImage& drawn, Point point) const
    {
        return drawn.pixel(canvas.toView(point).toPoint());
    }

    QRgb colorBesideTheLinesAt(const QImage& drawn, Point point) const
    {
        return drawn.pixel(canvas.toView(point).toPoint() + QPoint(2, 2));
    }
};

TEST_F(WiringCanvasDrawingTests, PlacementWithoutANewCircuitChangesNothing)
{
    const auto before = image();
    canvas.startPlacement("resistor");

    click(gridPoint(0, 0));
    press(Qt::Key_Escape);

    EXPECT_EQ(emitted<PlaceComponent>().size(), 1U);
    EXPECT_EQ(image(), before);
}

TEST_F(WiringCanvasDrawingTests, RotatedResistorJoinsItsTwoPins)
{
    const auto empty = image();

    canvas.setCircuit({.components = {verticalResistor(gridPoint(0, -2), gridPoint(0, 2))}},
                      {.componentPins = {{0, 1}}});

    const auto drawn = image();
    EXPECT_NE(colorAt(drawn, gridPoint(0, -2)), colorAt(empty, gridPoint(0, -2)));
    EXPECT_NE(colorAt(drawn, gridPoint(0, 2)), colorAt(empty, gridPoint(0, 2)));
    EXPECT_EQ(colorAt(drawn, gridPoint(-2, 0)), colorAt(empty, gridPoint(-2, 0)));
}

TEST_F(WiringCanvasDrawingTests, EachReferenceIsShown)
{
    auto resistor = horizontalResistor(gridPoint(-2, 0), gridPoint(2, 0));
    canvas.setCircuit({.components = {resistor}}, {.componentPins = {{0, 1}}});
    const auto first = image();

    resistor.reference = "R2";
    canvas.setCircuit({.components = {resistor}}, {.componentPins = {{0, 1}}});

    EXPECT_NE(image(), first);
}

TEST_F(WiringCanvasDrawingTests, EachTypeWithTheSamePinsHasItsOwnSymbol)
{
    auto component = horizontalResistor(gridPoint(-2, 0), gridPoint(2, 0));
    canvas.setCircuit({.components = {component}}, {.componentPins = {{0, 1}}});
    const auto resistor = image();
    component.library_id = "led";
    canvas.setCircuit({.components = {component}}, {.componentPins = {{0, 1}}});
    const auto led = image();
    component.library_id = "switch";

    canvas.setCircuit({.components = {component}}, {.componentPins = {{0, 1}}});

    EXPECT_NE(resistor, led);
    EXPECT_NE(image(), resistor);
    EXPECT_NE(image(), led);
}

TEST_F(WiringCanvasDrawingTests, ChosenComponentIsPreviewedUnderTheMouse)
{
    const auto before = image();
    canvas.startPlacement("resistor");

    moveTo(gridPoint(5, 5));

    EXPECT_NE(colorAt(image(), gridPoint(3, 5)), colorAt(before, gridPoint(3, 5)));
    EXPECT_NE(colorAt(image(), gridPoint(7, 5)), colorAt(before, gridPoint(7, 5)));
    EXPECT_TRUE(commands.empty());
}

TEST_F(WiringCanvasDrawingTests, StartedWireIsPreviewedUpToTheMouse)
{
    const auto before = image();
    click(gridPoint(0, 0));

    moveTo(gridPoint(4, 2));

    EXPECT_NE(colorAt(image(), gridPoint(2, 0)), colorAt(before, gridPoint(2, 0)));
    EXPECT_NE(colorAt(image(), gridPoint(4, 1)), colorAt(before, gridPoint(4, 1)));
    EXPECT_TRUE(commands.empty());
}

TEST_F(WiringCanvasDrawingTests, PinsAndWiresOfANetShareTheirColor)
{
    const Circuit circuit{.components = {horizontalResistor(gridPoint(-2, 0), gridPoint(2, 0))},
                          .wires = {{.points = {gridPoint(2, 0), gridPoint(8, 0)}}, rowWire(5)}};

    canvas.setCircuit(circuit, {.componentPins = {{4, 7}}, .wires = {7, 7}});

    const auto drawn = image();
    EXPECT_EQ(colorAt(drawn, gridPoint(2, 0)), colorAt(drawn, gridPoint(5, 0)));
    EXPECT_EQ(colorAt(drawn, gridPoint(5, 5)), colorAt(drawn, gridPoint(5, 0)));
    EXPECT_NE(colorAt(drawn, gridPoint(-2, 0)), colorAt(drawn, gridPoint(5, 0)));
}

TEST_F(WiringCanvasDrawingTests, CrossingWiresOfDifferentNetsHaveDifferentColors)
{
    const Circuit circuit{.wires = {rowWire(0), {.points = {gridPoint(0, -4), gridPoint(0, 4)}}}};

    canvas.setCircuit(circuit, {.wires = {0, 1}});

    EXPECT_NE(colorAt(image(), gridPoint(3, 0)), colorAt(image(), gridPoint(0, 3)));
}

TEST_F(WiringCanvasDrawingTests, EightNetsWithAnyNumbersHaveDifferentColors)
{
    Circuit circuit;
    CircuitNets nets;
    for (std::size_t index = 0; index < 8; ++index) {
        circuit.wires.push_back(rowWire(static_cast<std::int64_t>(index)));
        nets.wires.push_back(index * 840);
    }

    canvas.setCircuit(circuit, nets);

    const auto drawn = image();
    std::set<QRgb> colors;
    for (std::int64_t row = 0; row < 8; ++row) {
        colors.insert(colorAt(drawn, gridPoint(3, row)));
    }
    EXPECT_EQ(colors.size(), 8U);
}

TEST_F(WiringCanvasDrawingTests, FortyNetsHaveFortyColors)
{
    Circuit circuit;
    CircuitNets nets;
    for (std::int64_t column = -19; column <= 20; ++column) {
        circuit.wires.push_back({.points = {gridPoint(column, -4), gridPoint(column, 4)}});
        nets.wires.push_back(nets.wires.size());
    }

    canvas.setCircuit(circuit, nets);

    const auto drawn = image();
    std::set<QRgb> colors;
    for (std::int64_t column = -19; column <= 20; ++column) {
        colors.insert(colorAt(drawn, gridPoint(column, 1)));
    }
    EXPECT_EQ(colors.size(), 40U);
}

TEST_F(WiringCanvasDrawingTests, SeparateGroundNetsShareAColorThatNoOtherNetUses)
{
    Circuit circuit{.components = {groundAt(gridPoint(-6, -10)), groundAt(gridPoint(-6, -8))},
                    .wires = {rowWire(-10), rowWire(-8)}};
    CircuitNets nets{.componentPins = {{0}, {1}}, .wires = {0, 1}};
    for (std::size_t index = 0; index < 12; ++index) {
        circuit.wires.push_back(rowWire(static_cast<std::int64_t>(index)));
        nets.wires.push_back(index + 2);
    }

    canvas.setCircuit(circuit, nets);

    const auto drawn = image();
    const auto ground = colorAt(drawn, gridPoint(3, -10));
    EXPECT_EQ(colorAt(drawn, gridPoint(3, -8)), ground);
    for (std::int64_t row = 0; row < 12; ++row) {
        EXPECT_NE(colorAt(drawn, gridPoint(3, row)), ground) << "row " << row;
    }
}

struct JunctionCase {
    std::string name;
    Circuit circuit;
    bool hasDot;
};

void PrintTo(const JunctionCase& junction, std::ostream* output)
{
    *output << junction.name;
}

class WiringCanvasJunctionTests : public WiringCanvasDrawingTests,
                                  public ::testing::WithParamInterface<JunctionCase> {};

TEST_P(WiringCanvasJunctionTests, DotAtTheOriginOnlyOnAJunction)
{
    const auto& circuit = GetParam().circuit;
    const auto empty = image();

    canvas.setCircuit(circuit, {.componentPins = {circuit.components.size(), std::vector<std::size_t>{0, 1}},
                                .wires = std::vector<std::size_t>(circuit.wires.size(), 0)});

    const auto drawn = image();
    EXPECT_NE(colorAt(drawn, gridPoint(0, 0)), colorAt(empty, gridPoint(0, 0)));
    EXPECT_EQ(colorBesideTheLinesAt(drawn, gridPoint(0, 0)) != colorBesideTheLinesAt(empty, gridPoint(0, 0)),
              GetParam().hasDot);
}

const Wire throughTheOrigin = rowWire(0);
const Wire downFromTheOrigin{.points = {gridPoint(0, 0), gridPoint(0, 4)}};
const Component resistorUpFromTheOrigin = verticalResistor(gridPoint(0, -4), gridPoint(0, 0));

INSTANTIATE_TEST_SUITE_P(
    Junctions, WiringCanvasJunctionTests,
    ::testing::Values(
        JunctionCase{"EndOnAnotherWire", {.wires = {throughTheOrigin, downFromTheOrigin}}, true},
        JunctionCase{"PinOnAPassingWire",
                     {.components = {resistorUpFromTheOrigin}, .wires = {throughTheOrigin}},
                     true},
        JunctionCase{"CrossingWithAPoint",
                     {.wires = {throughTheOrigin, {.points = {gridPoint(0, -4), gridPoint(0, 0), gridPoint(0, 4)}}}},
                     true},
        JunctionCase{"CornerOnAnotherWire",
                     {.wires = {throughTheOrigin, {.points = {gridPoint(4, 0), gridPoint(0, 0), gridPoint(0, 4)}}}},
                     true},
        JunctionCase{"TwoWiresOnAPin",
                     {.components = {resistorUpFromTheOrigin},
                      .wires = {downFromTheOrigin, {.points = {gridPoint(0, 0), gridPoint(4, 0)}}}},
                     true},
        JunctionCase{"CrossingWithoutPoints",
                     {.wires = {throughTheOrigin, {.points = {gridPoint(0, -4), gridPoint(0, 4)}}}},
                     false},
        JunctionCase{"PlainCorner", {.wires = {{.points = {gridPoint(-4, 0), gridPoint(0, 0), gridPoint(0, 4)}}}}, false},
        JunctionCase{"EndOnASinglePin",
                     {.components = {resistorUpFromTheOrigin}, .wires = {downFromTheOrigin}},
                     false},
        JunctionCase{"OverlappingEnd",
                     {.wires = {throughTheOrigin, {.points = {gridPoint(0, 0), gridPoint(8, 0)}}}},
                     false}),
    [](const auto& tested) { return tested.param.name; });

}
