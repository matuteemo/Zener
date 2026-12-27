#include "Symbols.hpp"

#include "Grid.hpp"
#include "SymbolDrawings.hpp"

#include <QPainter>
#include <QTransform>

#include <map>

namespace zener::ui {

namespace {

QPointF pinAt(double column, double row)
{
    return QPointF(column, row) * pixelsPerPitch;
}

std::vector<Lead> horizontalLeads(double bodyEnd)
{
    return {{pinAt(-2, 0), {-bodyEnd, 0}}, {pinAt(2, 0), {bodyEnd, 0}}};
}

std::vector<Lead> sourceLeads()
{
    return {{pinAt(0, -2), {0, -20}}, {pinAt(0, 2), {0, 20}}};
}

std::vector<Lead> bipolarLeads(double collectorSide)
{
    return {{pinAt(1, 2 * collectorSide), {20, 20 * collectorSide}},
            {pinAt(-2, 0), {-6, 0}},
            {pinAt(1, -2 * collectorSide), {20, -20 * collectorSide}}};
}

std::vector<Lead> mosfetLeads(double drainSide)
{
    return {{pinAt(1, 2 * drainSide), {20, 12 * drainSide}},
            {pinAt(-2, 0), {-9, 0}},
            {pinAt(1, -2 * drainSide), {20, -12 * drainSide}}};
}

const std::map<std::string_view, Symbol>& symbols()
{
    static const QRectF sourceBody(-20, -20, 40, 40);
    static const QRectF transistorBody(-20, -24, 48, 48);
    static const std::map<std::string_view, Symbol> table{
        {"dc_source", {"V", sourceLeads(), sourceBody, drawDcSource}},
        {"ac_source", {"V", sourceLeads(), sourceBody, drawAcSource}},
        {"pulse_source", {"V", sourceLeads(), sourceBody, drawPulseSource}},
        {"dc_supply", {"V", {{pinAt(0, 2), {0, 20}}}, sourceBody, drawDcSupply, true}},
        {"ac_supply", {"V", {{pinAt(0, 2), {0, 20}}}, sourceBody, drawAcSupply, true}},
        {"ground", {"GND", {{{0, 0}, {0, 0}}}, {-12, 8, 24, 14}, drawGround}},
        {"resistor", {"R", horizontalLeads(20), {-20, -10, 40, 20}, drawResistor}},
        {"capacitor", {"C", horizontalLeads(4), {-10, -14, 20, 28}, drawCapacitor}},
        {"inductor", {"L", horizontalLeads(20), {-20, -10, 40, 20}, drawInductor}},
        {"potentiometer",
         {"RV",
          {{pinAt(-2, 0), {-20, 0}}, {pinAt(0, -2), {0, -26}}, {pinAt(2, 0), {20, 0}}},
          {-20, -26, 40, 36},
          drawPotentiometer}},
        {"switch", {"S", horizontalLeads(19), {-19, -16, 38, 22}, drawSwitch}},
        {"push_button", {"S", horizontalLeads(19), {-19, -20, 38, 26}, drawPushButton}},
        {"diode", {"D", horizontalLeads(10), {-10, -10, 20, 20}, drawDiode}},
        {"led", {"D", horizontalLeads(10), {-10, -24, 25, 35}, drawLed}},
        {"led_red", {"D", horizontalLeads(10), {-10, -24, 25, 35}, drawLedRed}},
        {"led_yellow", {"D", horizontalLeads(10), {-10, -24, 25, 35}, drawLedYellow}},
        {"led_green", {"D", horizontalLeads(10), {-10, -24, 25, 35}, drawLedGreen}},
        {"led_blue", {"D", horizontalLeads(10), {-10, -24, 25, 35}, drawLedBlue}},
        {"led_white", {"D", horizontalLeads(10), {-10, -24, 25, 35}, drawLedWhite}},
        {"npn", {"Q", bipolarLeads(-1), transistorBody, drawNpn}},
        {"pnp", {"Q", bipolarLeads(1), transistorBody, drawPnp}},
        {"nmos", {"Q", mosfetLeads(-1), {-10, -18, 34, 36}, drawNmos}},
        {"pmos", {"Q", mosfetLeads(1), {-10, -18, 34, 36}, drawPmos}},
        {"op_amp",
         {"U",
          {{pinAt(-3, 1), {-40, 20}},
           {pinAt(-3, -1), {-40, -20}},
           {pinAt(3, 0), {40, 0}},
           {pinAt(0, -3), {0, -20}},
           {pinAt(0, 3), {0, 20}}},
          {-40, -40, 80, 80},
          drawOpAmp}},
        {"instrumentation_amplifier",
         {"U",
          {{pinAt(-3, 2), {-40, 40}},
           {pinAt(-3, -2), {-40, -40}},
           {pinAt(-3, -1), {-40, -20}},
           {pinAt(-3, 1), {-40, 20}},
           {pinAt(3, 0), {44, 0}},
           {pinAt(2, 4), {40, 40}},
           {pinAt(0, -4), {0, -27}},
           {pinAt(0, 4), {0, 27}}},
          {-40, -52, 84, 104},
          drawInstrumentationAmplifier}},
        {"oscilloscope",
         {"XSC",
          {{pinAt(-3, -1), {-40, -20}}, {pinAt(-3, 1), {-40, 20}}, {pinAt(0, 3), {0, 34}}},
          {-40, -34, 80, 68},
          drawOscilloscope}},
        {"multimeter",
         {"XMM",
          {{pinAt(-2, 3), {-40, 34}}, {pinAt(0, 3), {0, 34}}, {pinAt(2, 3), {40, 34}}},
          {-46, -34, 92, 68},
          drawMultimeter}},
    };
    return table;
}

QTransform turnOf(std::int64_t rotation)
{
    return QTransform().rotate(static_cast<double>(rotation));
}

}

const Symbol& symbolOf(std::string_view libraryId)
{
    static const Symbol unknown{"X", horizontalLeads(20), {-20, -10, 40, 20}, drawResistor};
    const auto found = symbols().find(libraryId);
    return found == symbols().end() ? unknown : found->second;
}

QRectF turnedBody(const Symbol& symbol, std::int64_t rotation)
{
    return turnOf(rotation).mapRect(symbol.body);
}

void drawSymbolBody(QPainter& painter, const Symbol& symbol, QPointF center, std::int64_t rotation,
                    const SymbolState& state)
{
    painter.save();
    painter.translate(center);
    if (!symbol.uprightBody) {
        painter.rotate(static_cast<double>(rotation));
    }
    symbol.drawBody(painter, state);
    painter.restore();
}

}
