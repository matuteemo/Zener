#pragma once

#include <zener/contracts/Formats.hpp>

#include <QFontMetricsF>
#include <QPointF>
#include <QRectF>

#include <optional>
#include <string>

namespace zener::ui {

QRectF referenceArea(const contracts::Component& component, const QFontMetricsF& metrics);
std::optional<std::string> referenceAt(QPointF scenePoint, const contracts::Circuit& circuit,
                                       const QFontMetricsF& metrics);

}
