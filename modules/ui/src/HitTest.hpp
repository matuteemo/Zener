#pragma once

#include <zener/contracts/Formats.hpp>

#include <QPointF>
#include <QRectF>

#include <optional>
#include <set>
#include <string>

namespace zener::ui {

QRectF areaOf(const contracts::Component& component);
std::optional<std::string> componentAt(QPointF scenePoint, const contracts::Circuit& circuit);
std::optional<std::string> wireAt(contracts::Point point, const contracts::Circuit& circuit);
bool isPin(contracts::Point point, const contracts::Circuit& circuit);
std::set<std::string> elementsInside(const QRectF& box, const contracts::Circuit& circuit);

}
