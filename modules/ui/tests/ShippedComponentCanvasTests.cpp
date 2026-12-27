#include "GestureFixture.hpp"

#include <zener/library/ComponentLibrary.hpp>
#include <zener/schematic/Connectivity.hpp>
#include <zener/schematic/Schematic.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <map>
#include <ostream>
#include <string>
#include <tuple>
#include <vector>

namespace {

using zener::contracts::Circuit;
using zener::contracts::PlaceComponent;
using zener::schematic::Schematic;
using zener::ui::samples::GestureFixture;
using zener::ui::samples::gridPoint;

const std::vector<std::string> everyComponent{
    "dc_source", "ac_source",  "pulse_source", "dc_supply", "ac_supply", "ground",   "resistor",  "capacitor",
    "inductor",  "potentiometer", "switch",    "push_button", "diode",  "led",
    "led_red",   "led_yellow", "led_green",    "led_blue", "led_white", "npn",
    "pnp",       "nmos",       "pmos",         "op_amp",   "instrumentation_amplifier",
    "oscilloscope",            "multimeter"};

std::string withoutUnderscores(std::string text)
{
    std::erase(text, '_');
    return text;
}

class ShippedComponentCanvas : public GestureFixture {
protected:
    Circuit circuitWith(const std::string& libraryId, std::int64_t rotation = 0) const
    {
        Schematic schematic{library};
        schematic.place({.id = "5b0c7f0e-3a52-4c55-9a0e-0d5a3f1f6a01",
                         .reference = "X1",
                         .library_id = libraryId,
                         .rotation = rotation});
        return schematic.circuit();
    }

    void show(const Circuit& circuit) { canvas.setCircuit(circuit, zener::schematic::findNets(circuit)); }

    void preview(const std::string& libraryId, std::int64_t rotation)
    {
        canvas.startPlacement(libraryId);
        for (std::int64_t angle = 0; angle < rotation; angle += 90) {
            press(Qt::Key_R);
        }
        moveTo(gridPoint(0, 0));
    }

    QRgb colorAt(const QImage& drawn, zener::contracts::Point point) const
    {
        return drawn.pixel(canvas.toView(point).toPoint());
    }

    const zener::library::ComponentLibrary library{ZENER_LIBRARY_DIR};
};

class RotatedComponentCanvasTests : public ShippedComponentCanvas,
                                    public ::testing::WithParamInterface<std::tuple<std::string, std::int64_t>> {};

TEST_P(RotatedComponentCanvasTests, LeadEndsAtEachPinOfThePlacedComponent)
{
    const auto [libraryId, rotation] = GetParam();
    const auto circuit = circuitWith(libraryId, rotation);
    const auto empty = image();

    show(circuit);

    const auto drawn = image();
    for (const auto& pin : circuit.components.front().pins) {
        EXPECT_NE(colorAt(drawn, pin.position), colorAt(empty, pin.position)) << pin.name;
    }
}

TEST_P(RotatedComponentCanvasTests, LeadEndsAtEachPinOfThePreview)
{
    const auto [libraryId, rotation] = GetParam();
    const auto circuit = circuitWith(libraryId, rotation);
    const auto empty = image();

    preview(libraryId, rotation);

    const auto drawn = image();
    for (const auto& pin : circuit.components.front().pins) {
        EXPECT_NE(colorAt(drawn, pin.position), colorAt(empty, pin.position)) << pin.name;
    }
}

TEST_P(RotatedComponentCanvasTests, PreviewCoversOnlyWhatThePlacedComponentDraws)
{
    const auto [libraryId, rotation] = GetParam();
    const auto empty = image();
    preview(libraryId, rotation);
    const auto previewed = image();
    press(Qt::Key_Escape);

    show(circuitWith(libraryId, rotation));

    const auto placed = image();
    int outside = 0;
    for (int y = 0; y < empty.height(); ++y) {
        for (int x = 0; x < empty.width(); ++x) {
            const bool isPreviewed = previewed.pixel(x, y) != empty.pixel(x, y);
            outside += isPreviewed && placed.pixel(x, y) == empty.pixel(x, y) ? 1 : 0;
        }
    }
    EXPECT_EQ(outside, 0);
}

INSTANTIATE_TEST_SUITE_P(EveryComponent, RotatedComponentCanvasTests,
                         ::testing::Combine(::testing::ValuesIn(everyComponent), ::testing::Values(0, 90, 180, 270)),
                         [](const auto& tested) {
                             return withoutUnderscores(std::get<0>(tested.param)) +
                                    std::to_string(std::get<1>(tested.param));
                         });

class ShippedComponentCanvasTests : public ShippedComponentCanvas {};

TEST_F(ShippedComponentCanvasTests, EveryComponentHasItsOwnSymbol)
{
    std::map<std::string, QImage> symbols;

    for (const auto& libraryId : everyComponent) {
        show(circuitWith(libraryId));
        symbols.emplace(libraryId, image());
    }

    for (auto first = symbols.begin(); first != symbols.end(); ++first) {
        for (auto second = std::next(first); second != symbols.end(); ++second) {
            EXPECT_NE(first->second, second->second) << first->first << " and " << second->first;
        }
    }
}

struct ReferenceCase {
    std::string libraryId;
    std::string reference;
};

void PrintTo(const ReferenceCase& tested, std::ostream* output)
{
    *output << tested.libraryId;
}

class ReferenceCanvasTests : public ShippedComponentCanvas, public ::testing::WithParamInterface<ReferenceCase> {};

TEST_P(ReferenceCanvasTests, NewComponentGetsTheFirstReferenceOfItsType)
{
    canvas.startPlacement(GetParam().libraryId);

    click(gridPoint(0, 0));

    const auto placements = emitted<PlaceComponent>();
    ASSERT_EQ(placements.size(), 1U);
    EXPECT_EQ(placements.front().reference, GetParam().reference);
}

INSTANTIATE_TEST_SUITE_P(EveryNewComponent, ReferenceCanvasTests,
                         ::testing::Values(ReferenceCase{"ac_source", "V1"}, ReferenceCase{"pulse_source", "V1"},
                                           ReferenceCase{"dc_supply", "V1"}, ReferenceCase{"ac_supply", "V1"},
                                           ReferenceCase{"capacitor", "C1"}, ReferenceCase{"inductor", "L1"},
                                           ReferenceCase{"potentiometer", "RV1"}, ReferenceCase{"push_button", "S1"},
                                           ReferenceCase{"diode", "D1"}, ReferenceCase{"led_red", "D1"},
                                           ReferenceCase{"led_yellow", "D1"}, ReferenceCase{"led_green", "D1"},
                                           ReferenceCase{"led_blue", "D1"}, ReferenceCase{"led_white", "D1"},
                                           ReferenceCase{"npn", "Q1"}, ReferenceCase{"pnp", "Q1"},
                                           ReferenceCase{"nmos", "Q1"}, ReferenceCase{"pmos", "Q1"},
                                           ReferenceCase{"op_amp", "U1"},
                                           ReferenceCase{"instrumentation_amplifier", "U1"},
                                           ReferenceCase{"oscilloscope", "XSC1"},
                                           ReferenceCase{"multimeter", "XMM1"}),
                         [](const auto& tested) { return withoutUnderscores(tested.param.libraryId); });

TEST_F(ShippedComponentCanvasTests, BlueLedLightsUpBlueWhenCarryingNominalCurrent)
{
    const auto circuit = circuitWith("led_blue");
    const auto id = circuit.components.front().id;
    show(circuit);
    const auto unlit = image();

    canvas.setSimulation({.state = zener::contracts::SimulationState::Running, .brightness = {{id, 1.0}}});
    const auto lit = image();
    const auto color = lit.pixelColor((canvas.toView(gridPoint(0, 0)) + QPointF(-3, 2)).toPoint());

    EXPECT_NE(lit, unlit);
    EXPECT_GT(color.blueF(), color.redF() + 0.1);
    EXPECT_GT(color.blueF(), color.greenF() + 0.05);
}

TEST_F(ShippedComponentCanvasTests, ColoredLedsLightUpInDistinctExpectedColors)
{
    const auto litColorOf = [this](const std::string& libraryId) {
        const auto circuit = circuitWith(libraryId);
        const auto id = circuit.components.front().id;
        show(circuit);
        canvas.setSimulation({.state = zener::contracts::SimulationState::Running, .brightness = {{id, 1.0}}});
        return image().pixelColor((canvas.toView(gridPoint(0, 0)) + QPointF(-3, 2)).toPoint());
    };

    const auto red = litColorOf("led_red");
    const auto yellow = litColorOf("led_yellow");
    const auto green = litColorOf("led_green");
    const auto blue = litColorOf("led_blue");
    const auto white = litColorOf("led_white");

    EXPECT_GT(red.redF(), red.greenF() + 0.15);
    EXPECT_GT(red.redF(), red.blueF() + 0.15);
    EXPECT_GT(yellow.redF(), yellow.blueF() + 0.2);
    EXPECT_GT(yellow.greenF(), yellow.blueF() + 0.15);
    EXPECT_GT(green.greenF(), green.redF() + 0.15);
    EXPECT_GT(green.greenF(), green.blueF() + 0.1);
    EXPECT_GT(blue.blueF(), blue.redF() + 0.15);
    EXPECT_GT(blue.blueF(), blue.greenF() + 0.05);
    EXPECT_GT(white.redF(), 0.8);
    EXPECT_GT(white.greenF(), 0.8);
    EXPECT_GT(white.blueF(), 0.8);
}

}
