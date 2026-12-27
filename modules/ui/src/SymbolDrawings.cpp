#include "SymbolDrawings.hpp"

#include <QLineF>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QRadialGradient>

#include <algorithm>

namespace zener::ui {

namespace {

constexpr QColor lightColor(0xd9, 0x77, 0x24);
constexpr QColor redLedColor(0xc9, 0x3b, 0x32);
constexpr QColor yellowLedColor(0xd4, 0xb1, 0x2a);
constexpr QColor greenLedColor(0x38, 0x94, 0x54);
constexpr QColor blueLedColor(0x34, 0x78, 0xc6);
constexpr QColor whiteLedColor(0xf8, 0xfa, 0xfd);
constexpr QColor whiteHaloColor(0xd8, 0xe4, 0xf0);
constexpr double haloRadius = 26;
constexpr double haloOpacity = 0.45;
constexpr double arrowLength = 7;
constexpr double arrowAngle = 28;

QColor withOpacity(QColor color, double opacity)
{
    color.setAlphaF(static_cast<float>(opacity));
    return color;
}

void drawHalo(QPainter& painter, const QColor& color, double brightness)
{
    QRadialGradient halo(QPointF(0, 0), haloRadius);
    halo.setColorAt(0, withOpacity(color, haloOpacity * brightness));
    halo.setColorAt(1, withOpacity(color, 0));
    painter.save();
    painter.setPen(Qt::NoPen);
    painter.setBrush(halo);
    painter.drawEllipse(QPointF(0, 0), haloRadius, haloRadius);
    painter.restore();
}

void drawLedArrows(QPainter& painter)
{
    for (const double start : {-8.0, 6.0}) {
        const QPointF tip(start + 8, -23);
        painter.drawLine(QPointF(start, -13), tip);
        painter.drawPolyline(QPolygonF{tip + QPointF(-5, 1), tip, tip + QPointF(-1, 5)});
    }
}

void drawColoredLed(QPainter& painter, const SymbolState& state, const QColor& color, const QColor& haloColor,
                    double offAlpha)
{
    painter.save();
    if (state.brightness > 0) {
        drawHalo(painter, haloColor, state.brightness);
        painter.setBrush(withOpacity(color, std::max(offAlpha, state.brightness)));
    } else {
        painter.setBrush(withOpacity(color, offAlpha));
    }
    drawDiode(painter, state);
    painter.setBrush(Qt::NoBrush);
    drawLedArrows(painter);
    painter.restore();
}

void drawArrowHead(QPainter& painter, QPointF from, QPointF tip)
{
    auto wing = QLineF(tip, from);
    wing.setLength(arrowLength);
    const auto direction = wing.angle();
    wing.setAngle(direction + arrowAngle);
    const auto first = wing.p2();
    wing.setAngle(direction - arrowAngle);
    painter.save();
    painter.setBrush(painter.pen().color());
    painter.drawPolygon(QPolygonF{tip, first, wing.p2()});
    painter.restore();
}

void drawPlus(QPainter& painter, QPointF center, double size)
{
    painter.drawLine(center - QPointF(size, 0), center + QPointF(size, 0));
    painter.drawLine(center - QPointF(0, size), center + QPointF(0, size));
}

void drawBipolar(QPainter& painter, double collectorSide, bool isArrowOutwards)
{
    const QPointF emitterStart(-6, -6 * collectorSide);
    const QPointF emitterEnd(20, -20 * collectorSide);
    const auto arrowPlace = QLineF(emitterStart, emitterEnd).pointAt(0.6);
    painter.drawEllipse(QPointF(4, 0), 24, 24);
    painter.drawLine(QPointF(-6, -13), QPointF(-6, 13));
    painter.drawLine(QPointF(-6, 6 * collectorSide), QPointF(20, 20 * collectorSide));
    painter.drawLine(emitterStart, emitterEnd);
    drawArrowHead(painter, isArrowOutwards ? emitterStart : emitterEnd, arrowPlace);
}

void drawMosfet(QPainter& painter, double drainSide, bool isArrowInwards)
{
    painter.drawLine(QPointF(-9, -13), QPointF(-9, 13));
    for (const double middle : {-12.0, 0.0, 12.0}) {
        painter.drawLine(QPointF(-3, middle - 4), QPointF(-3, middle + 4));
        painter.drawLine(QPointF(-3, middle), QPointF(20, middle));
    }
    painter.drawLine(QPointF(20, 0), QPointF(20, -12 * drainSide));
    drawArrowHead(painter, isArrowInwards ? QPointF(20, 0) : QPointF(-3, 0), QPointF(isArrowInwards ? 0 : 14, 0));
}

}

void drawDcSource(QPainter& painter, const SymbolState&)
{
    painter.drawEllipse(QPointF(0, 0), 20, 20);
    drawPlus(painter, {0, -9}, 5);
    painter.drawLine(QPointF(-5, 9), QPointF(5, 9));
}

void drawAcSource(QPainter& painter, const SymbolState&)
{
    painter.drawEllipse(QPointF(0, 0), 20, 20);
    drawPlus(painter, {0, -13}, 3);
    QPainterPath wave(QPointF(-12, 2));
    wave.cubicTo(-8, -10, -4, -10, 0, 2);
    wave.cubicTo(4, 14, 8, 14, 12, 2);
    painter.drawPath(wave);
}

void drawPulseSource(QPainter& painter, const SymbolState&)
{
    painter.drawEllipse(QPointF(0, 0), 20, 20);
    drawPlus(painter, {0, -13}, 3);
    painter.drawPolyline(QPolygonF{{-12, 8}, {-6, 8}, {-6, -4}, {2, -4}, {2, 8}, {8, 8}, {8, -4}, {12, -4}});
}

void drawDcSupply(QPainter& painter, const SymbolState&)
{
    painter.drawEllipse(QPointF(0, 0), 20, 20);
    painter.drawLine(QPointF(-10, -4), QPointF(10, -4));
    painter.save();
    painter.setBrush(painter.pen().color());
    painter.setPen(Qt::NoPen);
    for (const double x : {-8.0, 0.0, 8.0}) {
        painter.drawEllipse(QPointF(x, 5), 2, 2);
    }
    painter.restore();
}

void drawAcSupply(QPainter& painter, const SymbolState&)
{
    painter.drawEllipse(QPointF(0, 0), 20, 20);
    QPainterPath wave(QPointF(-12, 0));
    wave.cubicTo(-8, -12, -4, -12, 0, 0);
    wave.cubicTo(4, 12, 8, 12, 12, 0);
    painter.drawPath(wave);
}

void drawGround(QPainter& painter, const SymbolState&)
{
    painter.drawLine(QPointF(0, 2), QPointF(0, 10));
    painter.drawLine(QPointF(-12, 10), QPointF(12, 10));
    painter.drawLine(QPointF(-8, 15), QPointF(8, 15));
    painter.drawLine(QPointF(-4, 20), QPointF(4, 20));
}

void drawResistor(QPainter& painter, const SymbolState&)
{
    painter.drawRect(QRectF(-20, -7, 40, 14));
}

void drawCapacitor(QPainter& painter, const SymbolState&)
{
    painter.drawLine(QPointF(-4, -14), QPointF(-4, 14));
    painter.drawLine(QPointF(4, -14), QPointF(4, 14));
}

void drawInductor(QPainter& painter, const SymbolState&)
{
    constexpr int halfTurn = 180 * 16;
    for (const double left : {-20.0, -10.0, 0.0, 10.0}) {
        painter.drawArc(QRectF(left, -6, 10, 12), 0, halfTurn);
    }
}

void drawPotentiometer(QPainter& painter, const SymbolState& state)
{
    constexpr double railHeight = -26;
    const QPointF tip(-20 + 40 * state.wiperPosition, -8);
    painter.drawRect(QRectF(-20, -7, 40, 14));
    painter.drawPolyline(QPolygonF{{0, railHeight}, {tip.x(), railHeight}, tip});
    drawArrowHead(painter, {tip.x(), railHeight}, tip);
}

void drawSwitch(QPainter& painter, const SymbolState& state)
{
    painter.drawLine(QPointF(state.closed ? -13 : -14, 0), state.closed ? QPointF(13, 0) : QPointF(12, -13));
    painter.drawEllipse(QPointF(-16, 0), 3, 3);
    painter.drawEllipse(QPointF(16, 0), 3, 3);
}

void drawPushButton(QPainter& painter, const SymbolState& state)
{
    const double contact = state.closed ? -4 : -11;
    painter.drawEllipse(QPointF(-16, 0), 3, 3);
    painter.drawEllipse(QPointF(16, 0), 3, 3);
    painter.drawLine(QPointF(-18, contact), QPointF(18, contact));
    painter.drawLine(QPointF(0, contact), QPointF(0, contact - 8));
    painter.drawLine(QPointF(-6, contact - 8), QPointF(6, contact - 8));
}

void drawDiode(QPainter& painter, const SymbolState&)
{
    painter.drawPolygon(QPolygonF{{-10, -10}, {-10, 10}, {10, 0}});
    painter.drawLine(QPointF(10, -10), QPointF(10, 10));
}

void drawLed(QPainter& painter, const SymbolState& state)
{
    if (state.brightness > 0) {
        drawHalo(painter, lightColor, state.brightness);
        painter.setBrush(withOpacity(lightColor, state.brightness));
    }
    drawDiode(painter, state);
    drawLedArrows(painter);
}

void drawLedRed(QPainter& painter, const SymbolState& state)
{
    drawColoredLed(painter, state, redLedColor, redLedColor, 0.35);
}

void drawLedYellow(QPainter& painter, const SymbolState& state)
{
    drawColoredLed(painter, state, yellowLedColor, yellowLedColor, 0.42);
}

void drawLedGreen(QPainter& painter, const SymbolState& state)
{
    drawColoredLed(painter, state, greenLedColor, greenLedColor, 0.35);
}

void drawLedBlue(QPainter& painter, const SymbolState& state)
{
    drawColoredLed(painter, state, blueLedColor, blueLedColor, 0.35);
}

void drawLedWhite(QPainter& painter, const SymbolState& state)
{
    drawColoredLed(painter, state, whiteLedColor, whiteHaloColor, 0.85);
}

void drawNpn(QPainter& painter, const SymbolState&)
{
    drawBipolar(painter, -1, true);
}

void drawPnp(QPainter& painter, const SymbolState&)
{
    drawBipolar(painter, 1, false);
}

void drawNmos(QPainter& painter, const SymbolState&)
{
    drawMosfet(painter, -1, true);
}

void drawPmos(QPainter& painter, const SymbolState&)
{
    drawMosfet(painter, 1, false);
}

void drawOpAmp(QPainter& painter, const SymbolState&)
{
    painter.drawPolygon(QPolygonF{{-40, -40}, {-40, 40}, {40, 0}});
    painter.drawLine(QPointF(-33, -20), QPointF(-25, -20));
    drawPlus(painter, {-29, 20}, 4);
}

void drawInstrumentationAmplifier(QPainter& painter, const SymbolState&)
{
    painter.drawPolygon(QPolygonF{{-40, -52}, {-40, 52}, {44, 0}});
    painter.drawLine(QPointF(-35, -40), QPointF(-27, -40));
    drawPlus(painter, {-31, 40}, 4);
    painter.drawLine(QPointF(-40, -20), QPointF(-30, -20));
    painter.drawLine(QPointF(-40, 20), QPointF(-30, 20));
    painter.drawLine(QPointF(-30, -20), QPointF(-30, 20));
    painter.drawLine(QPointF(40, 40), QPointF(14, 19));
    painter.save();
    auto font = painter.font();
    font.setPixelSize(10);
    painter.setFont(font);
    painter.drawText(QRectF(-27, -8, 22, 16), Qt::AlignLeft | Qt::AlignVCenter, "Rg");
    painter.drawText(QRectF(12, 28, 26, 14), Qt::AlignCenter, "Ref");
    painter.restore();
}

void drawOscilloscope(QPainter& painter, const SymbolState&)
{
    painter.drawRect(QRectF(-40, -34, 80, 68));
    painter.drawRect(QRectF(-30, -24, 60, 38));
    QPainterPath wave(QPointF(-24, -5));
    wave.cubicTo(-16, -21, -8, -21, 0, -5);
    wave.cubicTo(8, 11, 16, 11, 24, -5);
    painter.drawPath(wave);
    painter.drawEllipse(QPointF(-16, 24), 5, 5);
    painter.drawEllipse(QPointF(16, 24), 5, 5);
}

void drawMultimeter(QPainter& painter, const SymbolState&)
{
    painter.drawRect(QRectF(-46, -34, 92, 68));
    painter.drawRect(QRectF(-34, -24, 68, 20));
    painter.drawEllipse(QPointF(0, 14), 12, 12);
    painter.drawLine(QPointF(0, 14), QPointF(8, 6));
    painter.drawEllipse(QPointF(-40, 26), 3, 3);
    painter.drawEllipse(QPointF(0, 29), 3, 3);
    painter.drawEllipse(QPointF(40, 26), 3, 3);
}

}
