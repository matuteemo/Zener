#include <zener/session/Session.hpp>

#include "SessionContent.hpp"

#include <zener/schematic/Connectivity.hpp>

#include <utility>
#include <variant>

namespace zener::session {

Session::Session(const contracts::IComponentResolver& resolver, contracts::ISimulator& simulator)
    : content{std::make_unique<Content>(resolver, simulator)}
{
}

Session::~Session() = default;

CommandResult Session::execute(const contracts::Command& command)
{
    try {
        std::visit([this](const auto& chosen) { content->apply(chosen); }, command);
    } catch (const Rejection& rejection) {
        return {.code = rejection.code, .message = rejection.message};
    }
    content->publishStateChange();
    return {};
}

void Session::advance()
{
    content->simulator.advance();
    content->publishStateChange();
}

contracts::Circuit Session::circuit() const
{
    return content->schematic.circuit();
}

contracts::CircuitNets Session::nets() const
{
    return schematic::findNets(content->schematic.circuit());
}

SimulationView Session::simulation() const
{
    const auto& simulator = content->simulator;
    SimulationView view{.state = simulator.state(),
                        .percentRealTime = simulator.percentRealTime(),
                        .lastError = simulator.lastError()};
    for (const auto& component : content->schematic.circuit().components) {
        const auto descriptor = content->resolver.resolve(component.library_id);
        if (descriptor && descriptor->control) {
            view.switchClosed.emplace(component.id, content->closedSwitches.contains(component.id));
        }
        if (descriptor && descriptor->wiper) {
            view.wiperPosition.emplace(component.id, content->wiperPositionOf(component));
        }
        if (descriptor && descriptor->light) {
            view.brightness.emplace(component.id, content->brightnessOf(component, *descriptor->light));
        }
    }
    return view;
}

std::optional<std::vector<Sample>> Session::samples(const Signal& signal) const
{
    return std::visit([this](const auto& chosen) { return content->samplesOf(chosen); }, signal);
}

Subscription Session::subscribe(std::function<void(const Event&)> listener)
{
    std::erase_if(content->listeners, [](const auto& subscribed) { return subscribed.expired(); });
    auto subscribed = std::make_shared<Listener>(std::move(listener));
    content->listeners.push_back(subscribed);
    return subscribed;
}

}
