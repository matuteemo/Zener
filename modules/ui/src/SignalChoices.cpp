#include "SignalChoices.hpp"

#include "NetColors.hpp"

#include <QStringList>

#include <algorithm>
#include <map>
#include <variant>

namespace zener::ui {

namespace {

constexpr std::size_t pinsOfAConnection = 2;

struct NetPins {
    std::vector<SignalChoice::Pin> pins;
    QStringList names;
};

std::map<std::size_t, NetPins> pinsOfNets(const contracts::Circuit& circuit, const contracts::CircuitNets& nets)
{
    std::map<std::size_t, NetPins> found;
    for (std::size_t index = 0; index < circuit.components.size(); ++index) {
        const auto& component = circuit.components[index];
        for (std::size_t pin = 0; pin < component.pins.size(); ++pin) {
            auto& net = found[nets.componentPins.at(index).at(pin)];
            net.pins.emplace_back(component.id, pin);
            net.names.append(QString::fromStdString(component.reference + "." + component.pins[pin].name));
        }
    }
    return found;
}

void addVoltages(const session::ISession& session, const contracts::Circuit& circuit,
                 std::vector<SignalChoice>& choices)
{
    const auto nets = session.nets();
    const auto colors = colorsOfNets(circuit, nets);
    for (const auto& [index, net] : pinsOfNets(circuit, nets)) {
        const session::Signal signal = session::NetVoltage{index};
        if (net.pins.size() >= pinsOfAConnection && session.samples(signal)) {
            choices.push_back({.label = "V(" + net.names.join(", ") + ")",
                               .unit = "V",
                               .signal = signal,
                               .pins = net.pins,
                               .color = colors.at(index)});
        }
    }
}

void addCurrents(const session::ISession& session, const contracts::Circuit& circuit,
                 std::vector<SignalChoice>& choices)
{
    std::map<std::string, std::string> idsByReference;
    for (const auto& component : circuit.components) {
        idsByReference.emplace(component.reference, component.id);
    }
    for (const auto& [reference, id] : idsByReference) {
        const session::Signal signal = session::ComponentCurrent{id};
        if (session.samples(signal)) {
            choices.push_back({.label = QString::fromStdString("I(" + reference + ")"), .unit = "A", .signal = signal});
        }
    }
}

}

std::vector<SignalChoice> signalChoices(const session::ISession& session)
{
    const auto circuit = session.circuit();
    std::vector<SignalChoice> choices;
    addVoltages(session, circuit, choices);
    addCurrents(session, circuit, choices);
    return choices;
}

std::optional<std::size_t> findSameSignal(const SignalChoice& chosen, const std::vector<SignalChoice>& choices)
{
    const auto positionWhere = [&choices](const auto& isSame) -> std::optional<std::size_t> {
        const auto found = std::ranges::find_if(choices, isSame);
        return found == choices.end() ? std::nullopt
                                      : std::optional{static_cast<std::size_t>(found - choices.begin())};
    };
    if (chosen.pins.empty()) {
        return positionWhere([&](const SignalChoice& choice) { return choice.signal == chosen.signal; });
    }
    for (const auto& pin : chosen.pins) {
        const auto position = positionWhere(
            [&](const SignalChoice& choice) { return std::ranges::find(choice.pins, pin) != choice.pins.end(); });
        if (position) {
            return position;
        }
    }
    return std::nullopt;
}

}
