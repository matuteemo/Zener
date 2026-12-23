#include "ReferenceText.hpp"

#include "Grid.hpp"
#include "Symbols.hpp"

#include <QSizeF>
#include <QString>

#include <algorithm>
#include <cmath>
#include <ranges>

namespace zener::ui {

namespace {

constexpr double smallestDistanceBelow = 12;
constexpr double smallestDistanceBeside = 26;
constexpr double gap = 6;
constexpr double halfLine = 10;

QPointF automaticCenter(const contracts::Component& component, QSizeF text)
{
    const auto& symbol = symbolOf(component.library_id);
    const auto body = turnedBody(symbol, component.rotation);
    const auto position = toScene(component.position);
    const auto isPinWhere = [&](const auto& matches) {
        return std::ranges::any_of(component.pins, [&](const contracts::Pin& pin) {
            return matches(toScene(pin.position) - position);
        });
    };
    if (symbol.leads.size() > 1 && !isPinWhere([&](QPointF pin) { return pin.y() > body.bottom(); })) {
        return {0, std::max(smallestDistanceBelow, body.bottom() + 1) + text.height() / 2};
    }
    const bool isTakenBeside =
        isPinWhere([&](QPointF pin) { return pin.x() > body.right() && std::abs(pin.y()) < halfLine; });
    return {std::max(smallestDistanceBeside, body.right() + gap) + text.width() / 2,
            isTakenBeside ? body.bottom() : 0};
}

}

QRectF referenceArea(const contracts::Component& component, const QFontMetricsF& metrics)
{
    const QSizeF size(metrics.horizontalAdvance(QString::fromStdString(component.reference)), metrics.height());
    const auto center =
        component.reference_offset ? toScene(*component.reference_offset) : automaticCenter(component, size);
    QRectF area(QPointF(0, 0), size);
    area.moveCenter(toScene(component.position) + center);
    return area;
}

std::optional<std::string> referenceAt(QPointF scenePoint, const contracts::Circuit& circuit,
                                       const QFontMetricsF& metrics)
{
    for (const auto& component : std::views::reverse(circuit.components)) {
        if (referenceArea(component, metrics).contains(scenePoint)) {
            return component.id;
        }
    }
    return std::nullopt;
}

}
