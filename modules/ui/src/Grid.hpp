#pragma once

#include <zener/contracts/Formats.hpp>

#include <QPointF>

#include <vector>

namespace zener::ui {

inline constexpr int pixelsPerPitch = 20;

QPointF toScene(contracts::Point point);
contracts::Point toCircuit(QPointF scenePoint);
contracts::Point closestGridPoint(QPointF scenePoint);
void extendTo(contracts::Point target, std::vector<contracts::Point>& path);

}
