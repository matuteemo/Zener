#pragma once

#include "Symbols.hpp"

namespace zener::ui {

void drawDcSource(QPainter& painter, const SymbolState& state);
void drawAcSource(QPainter& painter, const SymbolState& state);
void drawPulseSource(QPainter& painter, const SymbolState& state);
void drawDcSupply(QPainter& painter, const SymbolState& state);
void drawAcSupply(QPainter& painter, const SymbolState& state);
void drawGround(QPainter& painter, const SymbolState& state);
void drawResistor(QPainter& painter, const SymbolState& state);
void drawCapacitor(QPainter& painter, const SymbolState& state);
void drawInductor(QPainter& painter, const SymbolState& state);
void drawPotentiometer(QPainter& painter, const SymbolState& state);
void drawSwitch(QPainter& painter, const SymbolState& state);
void drawPushButton(QPainter& painter, const SymbolState& state);
void drawDiode(QPainter& painter, const SymbolState& state);
void drawLed(QPainter& painter, const SymbolState& state);
void drawLedRed(QPainter& painter, const SymbolState& state);
void drawLedYellow(QPainter& painter, const SymbolState& state);
void drawLedGreen(QPainter& painter, const SymbolState& state);
void drawLedBlue(QPainter& painter, const SymbolState& state);
void drawLedWhite(QPainter& painter, const SymbolState& state);
void drawNpn(QPainter& painter, const SymbolState& state);
void drawPnp(QPainter& painter, const SymbolState& state);
void drawNmos(QPainter& painter, const SymbolState& state);
void drawPmos(QPainter& painter, const SymbolState& state);
void drawOpAmp(QPainter& painter, const SymbolState& state);
void drawInstrumentationAmplifier(QPainter& painter, const SymbolState& state);
void drawOscilloscope(QPainter& painter, const SymbolState& state);
void drawMultimeter(QPainter& painter, const SymbolState& state);

}
