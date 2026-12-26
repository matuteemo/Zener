#pragma once

#include "Junctions.hpp"
#include "Symbols.hpp"

#include <zener/contracts/CircuitNets.hpp>
#include <zener/contracts/Formats.hpp>
#include <zener/session/ISession.hpp>

#include <QColor>
#include <QPointF>
#include <QRectF>
#include <QSize>

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

class QPainter;

namespace zener::ui {

class CircuitPainter {
public:
    explicit CircuitPainter(QPainter& target);

    void drawBackground(QSize size, QPointF origin, double zoom);
    void drawSelection(const contracts::Circuit& circuit, const std::set<std::string>& selected);
    void drawCircuit(const contracts::Circuit& circuit, const contracts::CircuitNets& nets,
                     const session::SimulationView& simulation);
    void drawOverloads(const contracts::Circuit& circuit, const std::vector<session::Overload>& overloads);
    void drawComponentPreview(std::string_view libraryId, contracts::Point position, std::int64_t rotation);
    void drawVoltageProbePreview(contracts::Point position);
    void drawCurrentProbePreview(QPointF scenePosition, QPointF direction);
    void drawWirePreview(const std::vector<contracts::Point>& points);
    void drawMovementPreview(const contracts::Circuit& circuit, const std::set<std::string>& moved,
                             contracts::Point offset);
    void drawSelectionBox(const QRectF& box);

private:
    void drawPath(const std::vector<contracts::Point>& points, const QColor& color, double width);
    void drawComponent(const contracts::Component& component, const std::vector<std::size_t>& netOfPins,
                       const std::map<std::size_t, QColor>& colors, SymbolState state);
    void drawJunction(const Junction& junction, const QColor& color);
    void drawLead(QPointF pin, QPointF end, const QColor& color);
    void drawProbes(const contracts::Circuit& circuit, const contracts::CircuitNets& nets,
                    const std::map<std::size_t, QColor>& colors);
    void drawVoltageProbe(QPointF center, const QString& label, const std::optional<QColor>& netColor);
    void drawCurrentProbe(QPointF center, QPointF direction, const QString& label, const QColor& accentColor,
                          const QColor& inkColor);

    QPainter& painter;
};

}
