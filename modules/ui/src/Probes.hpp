#pragma once

#include <zener/contracts/Formats.hpp>

#include <QPointF>
#include <QRectF>
#include <QString>

#include <optional>
#include <set>
#include <string>

namespace zener::ui {

QString probeDisplayName(const contracts::Probe& probe);
std::optional<contracts::Point> probeAnchor(const contracts::Probe& probe, const contracts::Circuit& circuit);
std::optional<QPointF> currentProbeDirection(const contracts::Probe& probe, const contracts::Circuit& circuit);
QRectF probeArea(const contracts::Probe& probe, const contracts::Circuit& circuit);
std::optional<std::string> probeAt(QPointF scenePoint, const contracts::Circuit& circuit);
std::optional<contracts::ComponentPin> measurablePinAt(QPointF scenePoint, contracts::Point gridPoint,
                                                       const contracts::Circuit& circuit,
                                                       const std::optional<std::set<std::string>>& measurableIds);
std::string firstFreeProbeReference(const contracts::Circuit& circuit);
bool isProbeId(const std::string& id, const contracts::Circuit& circuit);

}
