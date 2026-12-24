#include "CircuitPainter.hpp"

#include "Grid.hpp"
#include "HitTest.hpp"
#include "NetColors.hpp"
#include "ReferenceText.hpp"

#include <QMarginsF>
#include <QPainter>
#include <QPolygonF>
#include <QTransform>

#include <cmath>

namespace zener::ui {

namespace {

constexpr QColor backgroundColor(0xf5, 0xf4, 0xef);
constexpr QColor gridColor(0xc4, 0xc3, 0xbb);
constexpr QColor symbolColor(0x2f, 0x34, 0x3b);
constexpr QColor previewColor(0x9a, 0xa0, 0xa8);
constexpr QColor selectionColor(0xa9, 0xcd, 0xf2);
constexpr QColor overloadOutlineColor(0xb8, 0x4a, 0x32);
constexpr QColor overloadBadgeColor(0xd8, 0x9a, 0x2b);
constexpr QColor boxColor(0x3b, 0x7d, 0xc4);
constexpr int boxOpacity = 40;
constexpr double wireWidth = 3;
constexpr double selectedWireWidth = 11;
constexpr QMarginsF selectionMargins(5, 5, 5, 5);
constexpr QMarginsF overloadMargins(4, 4, 4, 4);
constexpr double selectionRadius = 5;
constexpr double zoomOfSparseGrid = 0.5;
constexpr int pitchesOfSparseGrid = 5;
constexpr double symbolWidth = 2;
constexpr double junctionRadius = 5;

QPen penOf(const QColor& color, double width)
{
    return QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
}

SymbolState stateOf(const std::string& id, const session::SimulationView& simulation)
{
    const auto closed = simulation.switchClosed.find(id);
    const auto brightness = simulation.brightness.find(id);
    const auto wiper = simulation.wiperPosition.find(id);
    SymbolState state{.closed = closed != simulation.switchClosed.end() && closed->second,
                      .brightness = brightness == simulation.brightness.end() ? 0 : brightness->second};
    if (wiper != simulation.wiperPosition.end()) {
        state.wiperPosition = wiper->second;
    }
    return state;
}

}

CircuitPainter::CircuitPainter(QPainter& target)
    : painter(target)
{
    painter.setRenderHint(QPainter::Antialiasing);
}

void CircuitPainter::drawBackground(QSize size, QPointF origin, double zoom)
{
    painter.fillRect(QRect(QPoint(0, 0), size), backgroundColor);
    const auto step = pixelsPerPitch * zoom * (zoom < zoomOfSparseGrid ? pitchesOfSparseGrid : 1);
    for (double x = std::fmod(origin.x(), step); x < size.width(); x += step) {
        for (double y = std::fmod(origin.y(), step); y < size.height(); y += step) {
            painter.fillRect(QRectF(x - 1, y - 1, 2, 2), gridColor);
        }
    }
}

void CircuitPainter::drawSelection(const contracts::Circuit& circuit, const std::set<std::string>& selected)
{
    for (const auto& wire : circuit.wires) {
        if (selected.contains(wire.id)) {
            drawPath(wire.points, selectionColor, selectedWireWidth);
        }
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(selectionColor);
    for (const auto& component : circuit.components) {
        if (selected.contains(component.id)) {
            painter.drawRoundedRect(areaOf(component).marginsAdded(selectionMargins), selectionRadius,
                                    selectionRadius);
        }
    }
}

void CircuitPainter::drawCircuit(const contracts::Circuit& circuit, const contracts::CircuitNets& nets,
                                 const session::SimulationView& simulation)
{
    const auto colors = colorsOfNets(circuit, nets);
    for (std::size_t index = 0; index < circuit.wires.size(); ++index) {
        drawPath(circuit.wires[index].points, colors.at(nets.wires.at(index)), wireWidth);
    }
    for (std::size_t index = 0; index < circuit.components.size(); ++index) {
        const auto& component = circuit.components[index];
        drawComponent(component, nets.componentPins.at(index), colors, stateOf(component.id, simulation));
    }
    for (const auto& junction : findJunctions(circuit, nets)) {
        drawJunction(junction, colors.at(junction.net));
    }
}

void CircuitPainter::drawOverloads(const contracts::Circuit& circuit, const std::vector<session::Overload>& overloads)
{
    if (overloads.empty()) {
        return;
    }
    std::set<std::string_view> overloaded;
    for (const auto& overload : overloads) {
        overloaded.insert(overload.componentId);
    }
    for (const auto& component : circuit.components) {
        if (!overloaded.contains(component.id)) {
            continue;
        }
        const auto bounds = areaOf(component).marginsAdded(overloadMargins);
        painter.save();
        painter.setPen(QPen(overloadOutlineColor, 2.0, Qt::DashLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(bounds, selectionRadius, selectionRadius);
        const QPointF badgeCenter(bounds.right() + 4.0, bounds.top() - 4.0);
        const QPolygonF triangle{badgeCenter + QPointF(0.0, -9.0), badgeCenter + QPointF(-9.0, 7.0),
                                 badgeCenter + QPointF(9.0, 7.0)};
        painter.setPen(penOf(symbolColor, 1.5));
        painter.setBrush(overloadBadgeColor);
        painter.drawPolygon(triangle);
        auto font = painter.font();
        font.setBold(true);
        font.setPixelSize(11);
        painter.setFont(font);
        painter.drawText(QRectF(badgeCenter.x() - 6.0, badgeCenter.y() - 5.0, 12.0, 12.0), Qt::AlignCenter, "!");
        painter.restore();
    }
}

void CircuitPainter::drawComponentPreview(std::string_view libraryId, contracts::Point position,
                                          std::int64_t rotation)
{
    const auto center = toScene(position);
    const auto turn = QTransform().rotate(static_cast<double>(rotation));
    const auto& symbol = symbolOf(libraryId);
    for (const auto& lead : symbol.leads) {
        drawLead(center + turn.map(lead.pin), center + turn.map(lead.end), previewColor);
    }
    painter.setPen(penOf(previewColor, symbolWidth));
    painter.setBrush(Qt::NoBrush);
    drawSymbolBody(painter, symbol, center, rotation);
}

void CircuitPainter::drawWirePreview(const std::vector<contracts::Point>& points)
{
    drawPath(points, previewColor, wireWidth);
}

void CircuitPainter::drawMovementPreview(const contracts::Circuit& circuit, const std::set<std::string>& moved,
                                         contracts::Point offset)
{
    painter.save();
    painter.translate(toScene(offset));
    for (const auto& wire : circuit.wires) {
        if (moved.contains(wire.id)) {
            drawWirePreview(wire.points);
        }
    }
    for (const auto& component : circuit.components) {
        if (moved.contains(component.id)) {
            drawComponentPreview(component.library_id, component.position, component.rotation);
        }
    }
    painter.restore();
}

void CircuitPainter::drawSelectionBox(const QRectF& box)
{
    painter.setPen(QPen(boxColor, 1, Qt::DashLine));
    auto fill = boxColor;
    fill.setAlpha(boxOpacity);
    painter.setBrush(fill);
    painter.drawRect(box);
}

void CircuitPainter::drawPath(const std::vector<contracts::Point>& points, const QColor& color, double width)
{
    QPolygonF path;
    for (const auto point : points) {
        path.append(toScene(point));
    }
    painter.setPen(penOf(color, width));
    painter.setBrush(Qt::NoBrush);
    painter.drawPolyline(path);
}

void CircuitPainter::drawComponent(const contracts::Component& component, const std::vector<std::size_t>& netOfPins,
                                   const std::map<std::size_t, QColor>& colors, SymbolState state)
{
    const auto center = toScene(component.position);
    const auto turn = QTransform().rotate(static_cast<double>(component.rotation));
    const auto& symbol = symbolOf(component.library_id);
    painter.setPen(penOf(symbolColor, symbolWidth));
    painter.setBrush(Qt::NoBrush);
    drawSymbolBody(painter, symbol, center, component.rotation, state);
    painter.drawText(referenceArea(component, QFontMetricsF(painter.font())), Qt::AlignCenter | Qt::TextDontClip,
                     QString::fromStdString(component.reference));
    for (std::size_t pin = 0; pin < component.pins.size(); ++pin) {
        const auto start = toScene(component.pins[pin].position);
        const auto end = pin < symbol.leads.size() ? center + turn.map(symbol.leads[pin].end) : start;
        drawLead(start, end, colors.at(netOfPins.at(pin)));
    }
}

void CircuitPainter::drawJunction(const Junction& junction, const QColor& color)
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawEllipse(toScene(junction.position), junctionRadius, junctionRadius);
}

void CircuitPainter::drawLead(QPointF pin, QPointF end, const QColor& color)
{
    painter.setPen(penOf(color, wireWidth));
    if (pin == end) {
        painter.drawPoint(pin);
    } else {
        painter.drawLine(pin, end);
    }
}

}
