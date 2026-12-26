#include "Probes.hpp"

#include "Grid.hpp"

#include <zener/contracts/TextComparison.hpp>

#include <QLineF>

#include <algorithm>
#include <cmath>
#include <limits>
#include <ranges>

namespace zener::ui {

namespace {

constexpr double probeHitRadius = 14.0;
constexpr QRectF voltageHeadBox(-10.0, -28.0, 44.0, 32.0);
constexpr QRectF currentHeadBox(-16.0, -30.0, 32.0, 44.0);

const contracts::Component* findComponent(const contracts::Circuit& circuit, const std::string& id)
{
    const auto found = std::ranges::find(circuit.components, id, &contracts::Component::id);
    return found == circuit.components.end() ? nullptr : &*found;
}

const contracts::Pin* findPin(const contracts::Component& component, const std::string& name)
{
    const auto found = std::ranges::find(component.pins, name, &contracts::Pin::name);
    return found == component.pins.end() ? nullptr : &*found;
}

bool isCurrentMeasurable(const contracts::Component& component,
                         const std::optional<std::set<std::string>>& measurableIds)
{
    return measurableIds ? measurableIds->contains(component.id) : component.pins.size() == 2U;
}

bool probeNameUsed(const contracts::Circuit& circuit, const std::string& candidate)
{
    if (!circuit.probes) {
        return false;
    }
    return std::ranges::any_of(*circuit.probes, [&](const contracts::Probe& probe) {
        return contracts::equalIgnoringCase(probe.reference, candidate) ||
               contracts::equalIgnoringCase(probe.label.value_or(probe.reference), candidate);
    });
}

}

QString probeDisplayName(const contracts::Probe& probe)
{
    return QString::fromStdString(probe.label && !probe.label->empty() ? *probe.label : probe.reference);
}

std::optional<contracts::Point> probeAnchor(const contracts::Probe& probe, const contracts::Circuit& circuit)
{
    if (probe.position) {
        return *probe.position;
    }
    if (!probe.target) {
        return std::nullopt;
    }
    const auto* component = findComponent(circuit, probe.target->component_id);
    const auto* pin = component != nullptr ? findPin(*component, probe.target->pin) : nullptr;
    return pin != nullptr ? std::optional{pin->position} : std::nullopt;
}

std::optional<QPointF> currentProbeDirection(const contracts::Probe& probe, const contracts::Circuit& circuit)
{
    if (!probe.target) {
        return std::nullopt;
    }
    const auto* component = findComponent(circuit, probe.target->component_id);
    const auto* pin = component != nullptr ? findPin(*component, probe.target->pin) : nullptr;
    if (pin == nullptr) {
        return std::nullopt;
    }
    const QPointF delta = toScene(component->position) - toScene(pin->position);
    const double length = std::hypot(delta.x(), delta.y());
    if (length < 1e-6) {
        return QPointF(1.0, 0.0);
    }
    return QPointF(delta.x() / length, delta.y() / length);
}

QRectF probeArea(const contracts::Probe& probe, const contracts::Circuit& circuit)
{
    const auto anchor = probeAnchor(probe, circuit);
    if (!anchor) {
        return {};
    }
    const auto center = toScene(*anchor);
    return (probe.position ? voltageHeadBox : currentHeadBox).translated(center);
}

std::optional<std::string> probeAt(QPointF scenePoint, const contracts::Circuit& circuit)
{
    if (!circuit.probes) {
        return std::nullopt;
    }
    for (const auto& probe : std::views::reverse(*circuit.probes)) {
        const auto anchor = probeAnchor(probe, circuit);
        if (!anchor) {
            continue;
        }
        if (QLineF(toScene(*anchor), scenePoint).length() <= probeHitRadius ||
            probeArea(probe, circuit).contains(scenePoint)) {
            return probe.id;
        }
    }
    return std::nullopt;
}

std::optional<contracts::ComponentPin> measurablePinAt(QPointF scenePoint, contracts::Point gridPoint,
                                                       const contracts::Circuit& circuit,
                                                       const std::optional<std::set<std::string>>& measurableIds)
{
    std::optional<contracts::ComponentPin> best;
    double bestDistance = std::numeric_limits<double>::max();
    for (const auto& component : circuit.components) {
        if (!isCurrentMeasurable(component, measurableIds)) {
            continue;
        }
        for (const auto& pin : component.pins) {
            if (pin.position != gridPoint) {
                continue;
            }
            const auto delta = toScene(component.position) - scenePoint;
            const double distance = delta.x() * delta.x() + delta.y() * delta.y();
            if (distance < bestDistance) {
                bestDistance = distance;
                best = contracts::ComponentPin{.component_id = component.id, .pin = pin.name};
            }
        }
    }
    return best;
}

std::string firstFreeProbeReference(const contracts::Circuit& circuit)
{
    int number = 1;
    while (probeNameUsed(circuit, "TP" + std::to_string(number))) {
        ++number;
    }
    return "TP" + std::to_string(number);
}

bool isProbeId(const std::string& id, const contracts::Circuit& circuit)
{
    return circuit.probes && std::ranges::find(*circuit.probes, id, &contracts::Probe::id) != circuit.probes->end();
}

}
