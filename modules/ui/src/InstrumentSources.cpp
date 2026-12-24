#include "InstrumentSources.hpp"

#include "EngineeringText.hpp"
#include "SignalChoices.hpp"

#include <QLocale>

#include <algorithm>
#include <cmath>
#include <variant>

namespace zener::ui {

namespace {

constexpr double rateTolerance = 1e-6;

std::optional<std::string> pinNameOf(const contracts::Circuit& circuit, const SignalChoice::Pin& pin)
{
    const auto component = std::ranges::find(circuit.components, pin.first, &contracts::Component::id);
    if (component == circuit.components.end() || pin.second >= component->pins.size()) {
        return std::nullopt;
    }
    return component->pins[pin.second].name;
}

std::optional<std::size_t> netOfPin(const contracts::Circuit& circuit, const contracts::CircuitNets& nets,
                                    const contracts::ChannelSource& source)
{
    if (!source.pin) {
        return std::nullopt;
    }
    for (std::size_t index = 0; index < circuit.components.size(); ++index) {
        const auto& component = circuit.components[index];
        if (component.id != source.component_id) {
            continue;
        }
        for (std::size_t pin = 0; pin < component.pins.size(); ++pin) {
            if (component.pins[pin].name == *source.pin) {
                return nets.componentPins.at(index).at(pin);
            }
        }
    }
    return std::nullopt;
}

}

std::vector<SourceEntry> instrumentSourceEntries(const session::ISession& session, SourceFilter filter)
{
    const auto circuit = session.circuit();
    std::vector<SourceEntry> entries{{"Wired pin", std::nullopt}};
    for (const auto& choice : signalChoices(session)) {
        if (std::holds_alternative<session::NetVoltage>(choice.signal)) {
            if (filter == SourceFilter::Currents || choice.pins.empty()) {
                continue;
            }
            const auto& firstPin = choice.pins.front();
            if (const auto name = pinNameOf(circuit, firstPin)) {
                entries.push_back({choice.label, contracts::ChannelSource{.component_id = firstPin.first, .pin = name}});
            }
        } else if (filter != SourceFilter::Voltages) {
            const auto& id = std::get<session::ComponentCurrent>(choice.signal).componentId;
            entries.push_back({choice.label, contracts::ChannelSource{.component_id = id}});
        }
    }
    return entries;
}

int findSourceIndex(const std::vector<SourceEntry>& entries, const contracts::Circuit& circuit,
                    const contracts::CircuitNets& nets, const std::optional<contracts::ChannelSource>& source)
{
    if (!source) {
        return 0;
    }
    for (std::size_t index = 1; index < entries.size(); ++index) {
        if (entries[index].source == source) {
            return static_cast<int>(index);
        }
    }
    const auto targetNet = netOfPin(circuit, nets, *source);
    if (!targetNet) {
        return 0;
    }
    for (std::size_t index = 1; index < entries.size(); ++index) {
        if (entries[index].source && netOfPin(circuit, nets, *entries[index].source) == targetNet) {
            return static_cast<int>(index);
        }
    }
    return 0;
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
