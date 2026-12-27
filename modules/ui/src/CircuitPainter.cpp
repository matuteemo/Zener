#include "CircuitPainter.hpp"

#include "EngineeringText.hpp"
#include "Grid.hpp"
#include "HitTest.hpp"
#include "NetColors.hpp"
#include "Probes.hpp"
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
constexpr QColor currentProbeAccentColor(0xb8, 0x76, 0x3e);
constexpr QColor looseProbeColor(0x88, 0x8e, 0x96);
constexpr QColor probeTagFillColor(0xf8, 0xf7, 0xf2);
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
constexpr double supplyValueGap = 6;

double parameterOrZero(const contracts::Component& component, const std::string& name)
{
    const auto found = component.parameters.find(name);
    return found == component.parameters.end() ? 0.0 : found->second;
}

QString supplyValueText(const contracts::Component& component)
{
    if (component.library_id == "dc_supply") {
        const auto text = engineeringText(parameterOrZero(component, "voltage"), "V");
        return text == "0 V" || text.startsWith('-') ? text : "+" + text;
    }
    if (component.library_id == "ac_supply") {
        return engineeringText(parameterOrZero(component, "amplitude"), "V") + " " +
               engineeringText(parameterOrZero(component, "frequency"), "Hz");
    }
    return {};
}

QRectF supplyValueArea(const contracts::Component& component, const QString& text, const QFontMetricsF& metrics)
{
    const QSizeF size(metrics.horizontalAdvance(text), metrics.height());
    const auto body = turnedBody(symbolOf(component.library_id), component.rotation);
    const auto angle = ((component.rotation % 360) + 360) % 360;
    QPointF offset(0, body.top() - supplyValueGap - size.height() / 2);
    if (angle == 180) {
        offset = {0, body.bottom() + supplyValueGap + size.height() / 2};
    } else if (angle == 270) {
        offset = {body.left() - supplyValueGap - size.width() / 2, 0};
    }
    QRectF area(QPointF(0, 0), size);
    area.moveCenter(toScene(component.position) + offset);
    return area;
}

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
    if (circuit.probes) {
        for (const auto& probe : *circuit.probes) {
            if (selected.contains(probe.id)) {
                const auto area = probeArea(probe, circuit);
                if (!area.isNull()) {
                    painter.drawRoundedRect(area.marginsAdded(selectionMargins), selectionRadius, selectionRadius);
                }
            }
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
    drawProbes(circuit, nets, colors);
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

void CircuitPainter::drawVoltageProbePreview(contracts::Point position)
{
    drawVoltageProbe(toScene(position), {}, std::nullopt);
}

void CircuitPainter::drawCurrentProbePreview(QPointF scenePosition, QPointF direction)
{
    drawCurrentProbe(scenePosition, direction, {}, previewColor, previewColor);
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
    if (circuit.probes) {
        for (const auto& probe : *circuit.probes) {
            if (!moved.contains(probe.id)) {
                continue;
            }
            if (probe.position) {
                drawVoltageProbePreview(*probe.position);
            } else if (const auto anchor = probeAnchor(probe, circuit)) {
                drawCurrentProbePreview(toScene(*anchor), currentProbeDirection(probe, circuit).value_or(QPointF(1, 0)));
            }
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
    const QFontMetricsF metrics(painter.font());
    painter.drawText(referenceArea(component, metrics), Qt::AlignCenter | Qt::TextDontClip,
                     QString::fromStdString(component.reference));
    if (const auto value = supplyValueText(component); !value.isEmpty()) {
        painter.drawText(supplyValueArea(component, value, metrics), Qt::AlignCenter | Qt::TextDontClip, value);
    }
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

void CircuitPainter::drawProbes(const contracts::Circuit& circuit, const contracts::CircuitNets& nets,
                                const std::map<std::size_t, QColor>& colors)
{
    if (!circuit.probes) {
        return;
    }
    for (std::size_t index = 0; index < circuit.probes->size(); ++index) {
        const auto& probe = (*circuit.probes)[index];
        const auto label = probeDisplayName(probe);
        if (probe.position) {
            std::optional<QColor> netColor;
            if (index < nets.probes.size() && nets.probes[index]) {
                const auto found = colors.find(*nets.probes[index]);
                netColor = found == colors.end() ? symbolColor : found->second;
            }
            drawVoltageProbe(toScene(*probe.position), label, netColor);
        } else if (const auto anchor = probeAnchor(probe, circuit)) {
            const auto direction = currentProbeDirection(probe, circuit).value_or(QPointF(1.0, 0.0));
            drawCurrentProbe(toScene(*anchor), direction, label, currentProbeAccentColor, symbolColor);
        }
    }
}

void CircuitPainter::drawVoltageProbe(QPointF center, const QString& label, const std::optional<QColor>& netColor)
{
    painter.save();
    const bool connected = netColor.has_value();
    const QColor outline = connected ? symbolColor : looseProbeColor;
    const QPen stemPen = connected ? penOf(outline, 1.8)
                                   : QPen(looseProbeColor, 1.6, Qt::DashLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(stemPen);
    painter.drawLine(center, center + QPointF(7.0, -7.0));
    painter.setBrush(connected ? *netColor : backgroundColor);
    const QPolygonF head{center + QPointF(5.0, -10.0), center + QPointF(13.0, -18.0),
                         center + QPointF(18.0, -13.0), center + QPointF(10.0, -5.0)};
    painter.drawPolygon(head);
    painter.setPen(Qt::NoPen);
    painter.setBrush(connected ? *netColor : looseProbeColor);
    painter.drawEllipse(center, 3.0, 3.0);
    if (!label.isEmpty()) {
        auto font = painter.font();
        font.setPointSizeF(std::max(8.0, font.pointSizeF() - 1.0));
        font.setBold(connected);
        painter.setFont(font);
        const QFontMetricsF metrics(font);
        const QRectF textBox(center.x() + 18.0, center.y() - 24.0, metrics.horizontalAdvance(label) + 8.0,
                             metrics.height() + 4.0);
        painter.setPen(connected ? penOf(*netColor, 1.2) : stemPen);
        painter.setBrush(probeTagFillColor);
        painter.drawRoundedRect(textBox, 3.0, 3.0);
        painter.setPen(outline);
        painter.drawText(textBox, Qt::AlignCenter, label);
    }
    painter.restore();
}

void CircuitPainter::drawCurrentProbe(QPointF center, QPointF direction, const QString& label,
                                      const QColor& accentColor, const QColor& inkColor)
{
    painter.save();
    const QPointF perpendicular(-direction.y(), direction.x());
    painter.setPen(penOf(inkColor, 1.8));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(center, 7.5, 7.5);
    painter.setPen(penOf(accentColor, 2.2));
    painter.drawLine(center - direction * 5.0, center + direction * 6.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(accentColor);
    const QPolygonF arrow{center + direction * 11.0, center + direction * 3.0 + perpendicular * 4.5,
                          center + direction * 3.0 - perpendicular * 4.5};
    painter.drawPolygon(arrow);
    if (!label.isEmpty()) {
        auto font = painter.font();
        font.setPointSizeF(std::max(8.0, font.pointSizeF() - 1.0));
        font.setBold(true);
        painter.setFont(font);
        const QFontMetricsF metrics(font);
        const double width = metrics.horizontalAdvance(label) + 8.0;
        const double height = metrics.height() + 4.0;
        const QRectF textBox(center.x() - width / 2.0, center.y() - 11.0 - height, width, height);
        painter.setPen(penOf(accentColor, 1.2));
        painter.setBrush(probeTagFillColor);
        painter.drawRoundedRect(textBox, 3.0, 3.0);
        painter.setPen(inkColor);
        painter.drawText(textBox, Qt::AlignCenter, label);
    }
    painter.restore();
}

}
