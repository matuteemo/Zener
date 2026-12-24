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
    "dc_source", "ac_source",   "pulse_source", "ground", "resistor", "capacitor", "inductor",
    "potentiometer", "switch",  "push_button",  "diode",  "led",      "npn",       "pnp",
    "nmos",      "pmos",        "op_amp",       "oscilloscope",       "multimeter"};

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
                                           ReferenceCase{"capacitor", "C1"}, ReferenceCase{"inductor", "L1"},
                                           ReferenceCase{"potentiometer", "RV1"}, ReferenceCase{"push_button", "S1"},
                                           ReferenceCase{"diode", "D1"}, ReferenceCase{"npn", "Q1"},
                                           ReferenceCase{"pnp", "Q1"}, ReferenceCase{"nmos", "Q1"},
                                           ReferenceCase{"pmos", "Q1"}, ReferenceCase{"op_amp", "U1"},
                                           ReferenceCase{"oscilloscope", "XSC1"},
                                           ReferenceCase{"multimeter", "XMM1"}),
                         [](const auto& tested) { return withoutUnderscores(tested.param.libraryId); });

}
