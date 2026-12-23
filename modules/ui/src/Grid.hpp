#pragma once

#include <zener/contracts/Formats.hpp>

#include <QPointF>

namespace zener::ui {

inline constexpr int pixelsPerPitch = 20;

QPointF toScene(contracts::Point point);
contracts::Point toCircuit(QPointF scenePoint);
contracts::Point closestGridPoint(QPointF scenePoint);

}
