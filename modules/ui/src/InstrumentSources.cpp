#include "InstrumentSources.hpp"

#include "EngineeringText.hpp"
#include "Probes.hpp"

#include <zener/contracts/TextComparison.hpp>

#include <QLocale>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <set>

namespace zener::ui {

namespace {

constexpr double rateTolerance = 1e-6;

std::optional<std::size_t> netOfPin(const contracts::Circuit& circuit, const contracts::CircuitNets& nets,
                                    const std::string& componentId, std::string_view pinName)
{
    for (std::size_t index = 0; index < circuit.components.size(); ++index) {
        const auto& component = circuit.components[index];
        if (!contracts::equalIgnoringCase(component.id, componentId)) {
            continue;
        }
        for (std::size_t pin = 0; pin < component.pins.size(); ++pin) {
            if (component.pins[pin].name == pinName) {
                return nets.componentPins.at(index).at(pin);
            }
        }
    }
    return std::nullopt;
}

QStringList pinsOnNet(const contracts::Circuit& circuit, const contracts::CircuitNets& nets, std::size_t net,
                      const std::string& excludedComponentId, std::string_view excludedPinName)
{
    QStringList names;
    for (std::size_t index = 0; index < circuit.components.size(); ++index) {
        const auto& component = circuit.components[index];
        for (std::size_t pin = 0; pin < component.pins.size(); ++pin) {
            if (nets.componentPins.at(index).at(pin) != net) {
                continue;
            }
            if (!excludedComponentId.empty() && contracts::equalIgnoringCase(component.id, excludedComponentId) &&
                component.pins[pin].name == excludedPinName) {
                continue;
            }
            names.append(QString::fromStdString(component.reference + "." + component.pins[pin].name));
        }
    }
    return names;
}

QString wiredPinLabel(const contracts::Circuit& circuit, const contracts::CircuitNets& nets,
                      const std::string& instrumentId, std::string_view pinName)
{
    const auto wiredNet = netOfPin(circuit, nets, instrumentId, pinName);
    if (!wiredNet) {
        return "Not connected";
    }
    const auto connected = pinsOnNet(circuit, nets, *wiredNet, instrumentId, pinName);
    return connected.isEmpty() ? "Not connected" : "Wired: " + connected.join(", ");
}

std::set<std::size_t> namedNetsOf(const contracts::CircuitNets& nets)
{
    std::set<std::size_t> found;
    for (const auto& pins : nets.componentPins) {
        found.insert(pins.begin(), pins.end());
    }
    return found;
}

bool probeMatchesFilter(const contracts::Probe& probe, SourceFilter filter)
{
    switch (filter) {
    case SourceFilter::All:
        return true;
    case SourceFilter::Voltages:
        return probe.position.has_value();
    case SourceFilter::Currents:
        return probe.target.has_value();
    case SourceFilter::None:
        return false;
    }
    return false;
}

bool probeHasReading(const session::ISession& session, const contracts::CircuitNets& nets,
                     const std::set<std::size_t>& namedNets, std::size_t index, const contracts::Probe& probe)
{
    if (probe.position) {
        return index < nets.probes.size() && nets.probes[index] && namedNets.contains(*nets.probes[index]);
    }
    return probe.target && session.samples(session::ComponentCurrent{probe.target->component_id}).has_value();
}

std::optional<QString> legacySourceLabel(const contracts::Circuit& circuit, const contracts::CircuitNets& nets,
                                         const contracts::ChannelSource& source)
{
    if (source.pin) {
        const auto targetNet = netOfPin(circuit, nets, source.component_id, *source.pin);
        if (!targetNet) {
            return std::nullopt;
        }
        const auto names = pinsOnNet(circuit, nets, *targetNet, {}, {});
        return names.isEmpty() ? std::nullopt : std::optional{"V(" + names.join(", ") + ")"};
    }
    const auto component = std::ranges::find_if(circuit.components, [&](const auto& candidate) {
        return contracts::equalIgnoringCase(candidate.id, source.component_id);
    });
    if (component == circuit.components.end()) {
        return std::nullopt;
    }
    return QString::fromStdString("I(" + component->reference + ")");
}

}

SourceList instrumentSourceList(const session::ISession& session, const std::string& instrumentId,
                                std::string_view pinName, SourceFilter filter, const SourceSelection& current)
{
    const auto circuit = session.circuit();
    const auto nets = session.nets();
    const auto namedNets = namedNetsOf(nets);
    SourceList result;
    result.entries.push_back({wiredPinLabel(circuit, nets, instrumentId, pinName), {}});

    bool matchedProbe = false;
    if (circuit.probes) {
        for (std::size_t index = 0; index < circuit.probes->size(); ++index) {
            const auto& probe = (*circuit.probes)[index];
            const bool isCurrent = current.probeId && contracts::equalIgnoringCase(*current.probeId, probe.id);
            const bool readable = probeHasReading(session, nets, namedNets, index, probe);
            if ((probeMatchesFilter(probe, filter) && readable) || isCurrent) {
                const auto name = probeDisplayName(probe);
                result.entries.push_back({name, {.probeId = probe.id}});
                if (isCurrent) {
                    result.selectedIndex = static_cast<int>(result.entries.size()) - 1;
                    matchedProbe = true;
                    if (!readable) {
                        result.disconnectedProbe = name;
                    }
                }
            }
        }
    }

    if (!matchedProbe && !current.probeId && current.source) {
        if (const auto label = legacySourceLabel(circuit, nets, *current.source)) {
            result.entries.push_back({*label, {.source = *current.source}});
            result.selectedIndex = static_cast<int>(result.entries.size()) - 1;
        }
    }
    return result;
}

QString channelUnitOf(const contracts::Circuit& circuit, const SourceSelection& selection)
{
    if (selection.probeId && circuit.probes) {
        const auto probe = std::ranges::find_if(*circuit.probes, [&](const auto& candidate) {
            return contracts::equalIgnoringCase(candidate.id, *selection.probeId);
        });
        if (probe != circuit.probes->end()) {
            return probe->target ? "A" : "V";
        }
    }
    return selection.source && !selection.source->pin ? "A" : "V";
}

QString formatNumber(double value)
{
    return QString::number(value, 'g', QLocale::FloatingPointShortest);
}

QString formatOptionalNumber(const std::optional<double>& value)
{
    return value ? formatNumber(*value) : QString();
}

std::optional<double> parseOptionalNumber(const QString& text, bool& ok)
{
    const auto trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        ok = true;
        return std::nullopt;
    }
    const auto value = trimmed.toDouble(&ok);
    if (!ok || !std::isfinite(value)) {
        ok = false;
        return std::nullopt;
    }
    return value;
}

QString instrumentTitle(const session::ISession& session, const QString& kind, const std::string& id)
{
    const auto circuit = session.circuit();
    const auto component = std::ranges::find(circuit.components, id, &contracts::Component::id);
    return component == circuit.components.end() ? kind : kind + " — " + QString::fromStdString(component->reference);
}

QString rateWarning(double requestedRate, double effectiveRate)
{
    if (effectiveRate <= 0.0 || requestedRate <= effectiveRate * (1.0 + rateTolerance)) {
        return {};
    }
    return "Effective rate: " + engineeringText(effectiveRate, "S/s") + ", requested: " +
           engineeringText(requestedRate, "S/s") + " (needs a new run and can slow it)";
}

}
