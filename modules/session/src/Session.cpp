#include <zener/session/Session.hpp>

#include "SessionContent.hpp"

#include <zener/schematic/Connectivity.hpp>

#include <utility>
#include <variant>

namespace zener::session {

Session::Session(const contracts::IComponentResolver& resolver, contracts::ISimulator& simulator,
                 contracts::IProjectStore& store)
    : content{std::make_unique<Content>(resolver, simulator, store)}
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
    content->publishProjectChange();
    return {};
}

void Session::advance()
{
    content->simulator.advance();
    content->collectOverloads();
    content->publishStateChange();
    content->advanceInstruments();
}

void Session::takeAsInitialState()
{
    content->takeAsInitialState();
    content->publishProjectChange();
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

std::vector<Overload> Session::overloads() const
{
    return content->overloads();
}

ProjectView Session::project() const
{
    return content->project();
}

std::optional<std::vector<Sample>> Session::samples(const Signal& signal) const
{
    return std::visit([this](const auto& chosen) { return content->samplesOf(chosen); }, signal);
}

std::optional<contracts::OscilloscopeSettings> Session::oscilloscopeSettings(const std::string& id) const
{
    const auto* component = content->findComponent(id);
    return component == nullptr ? std::nullopt : content->bench.oscilloscopeSettings(*component);
}

std::optional<instruments::OscilloscopeView> Session::oscilloscopeView(const std::string& id,
                                                                       std::size_t columns) const
{
    if (!oscilloscopeSettings(id)) {
        return std::nullopt;
    }
    return content->bench.view(*content->findComponent(id), columns);
}

std::optional<ChannelSpectra> Session::oscilloscopeSpectra(const std::string& id) const
{
    if (!oscilloscopeSettings(id)) {
        return std::nullopt;
    }
    return content->bench.spectra(*content->findComponent(id));
}

std::optional<contracts::MultimeterSettings> Session::multimeterSettings(const std::string& id) const
{
    const auto* component = content->findComponent(id);
    return component == nullptr ? std::nullopt : content->bench.multimeterSettings(*component);
}

std::optional<instruments::MultimeterReading> Session::multimeterReading(const std::string& id) const
{
    if (!multimeterSettings(id)) {
        return std::nullopt;
    }
    return content->bench.reading(*content->findComponent(id));
}

Subscription Session::subscribe(std::function<void(const Event&)> listener)
{
    std::erase_if(content->listeners, [](const auto& subscribed) { return subscribed.expired(); });
    auto subscribed = std::make_shared<Listener>(std::move(listener));
    content->listeners.push_back(subscribed);
    return subscribed;
}

}
