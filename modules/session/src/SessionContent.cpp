#include "SessionContent.hpp"

#include <zener/contracts/Placeholders.hpp>
#include <zener/contracts/TextComparison.hpp>
#include <zener/library/LightOutput.hpp>
#include <zener/schematic/InvalidCircuit.hpp>
#include <zener/schematic/NetlistCompiler.hpp>
#include <zener/schematic/UnknownElement.hpp>

#include <algorithm>
#include <string_view>
#include <system_error>
#include <utility>

namespace zener::session {

namespace {

using contracts::Component;
using contracts::SimulationState;

constexpr std::string_view groundNode{"0"};
constexpr double centeredWiper = 0.5;

bool isActive(SimulationState state)
{
    return state == SimulationState::Running || state == SimulationState::Paused;
}

std::string sourceName(std::string_view text, const Component& component)
{
    return contracts::replacePlaceholders(text, [&](std::string_view name) {
        return name == "ref" ? std::optional{component.reference} : std::nullopt;
    });
}

contracts::Light lightOf(const Component& component, contracts::Light light)
{
    const auto nominalCurrent = component.parameters.find("nominal_current");
    if (nominalCurrent != component.parameters.end()) {
        light.nominal_current = nominalCurrent->second;
    }
    return light;
}

}

Session::Content::Content(const contracts::IComponentResolver& componentResolver,
                          contracts::ISimulator& usedSimulator)
    : resolver{componentResolver}, simulator{usedSimulator}, schematic{componentResolver},
      publishedState{usedSimulator.state()}
{
}

void Session::Content::apply(const contracts::PlaceComponent& command)
{
    edit("invalid_component", [&] { schematic.place(command); });
}

void Session::Content::apply(const contracts::AddWire& command)
{
    edit("invalid_wire", [&] { schematic.add(command); });
}

void Session::Content::apply(const contracts::MoveElements& command)
{
    edit("invalid_circuit", [&] { schematic.move(command); });
}

void Session::Content::apply(const contracts::DeleteElements& command)
{
    edit("invalid_circuit", [&] { schematic.remove(command); });
}

void Session::Content::apply(const contracts::SetParameters& command)
{
    edit("invalid_component", [&] { schematic.change(command); });
}

void Session::Content::apply(const contracts::StartSimulation&)
{
    requireInactive();
    const auto netlist = compile();
    try {
        simulator.start(netlist);
    } catch (const std::system_error& error) {
        throw Rejection{"simulator_unavailable", error.what()};
    }
    for (const auto& component : schematic.circuit().components) {
        if (closedSwitches.contains(component.id)) {
            operate(component, true);
        }
        sendWiperOf(component);
    }
}

void Session::Content::apply(const contracts::PauseSimulation&)
{
    if (simulator.state() != SimulationState::Running) {
        throw Rejection{"simulation_not_running", "the simulation is not running"};
    }
    simulator.pause();
}

void Session::Content::apply(const contracts::ResumeSimulation&)
{
    if (simulator.state() != SimulationState::Paused) {
        throw Rejection{"simulation_not_paused", "the simulation is not paused"};
    }
    simulator.resume();
}

void Session::Content::apply(const contracts::StopSimulation&)
{
    if (simulator.state() == SimulationState::Stopped) {
        throw Rejection{"simulation_not_running", "the simulation is already stopped"};
    }
    simulator.stop();
}

void Session::Content::apply(const contracts::SetSwitch& command)
{
    const auto& component = requireSwitch(command.component_id);
    if (closedSwitches.contains(component.id) == command.closed) {
        return;
    }
    if (command.closed) {
        closedSwitches.insert(component.id);
    } else {
        closedSwitches.erase(component.id);
    }
    operate(component, command.closed);
    publish(Event::SwitchChanged);
}

void Session::Content::apply(const contracts::SetWiper& command)
{
    const auto& component = requireComponent(command.component_id);
    if (!wiperOf(component)) {
        throw Rejection{"not_a_potentiometer", component.reference + " is not a potentiometer"};
    }
    if (!(command.position >= 0.0 && command.position <= 1.0)) {
        throw Rejection{"invalid_position", "the position of " + component.reference + " must be from 0 to 1"};
    }
    if (wiperPositionOf(component) == command.position) {
        return;
    }
    movedWipers[component.id] = command.position;
    sendWiperOf(component);
    publish(Event::WiperMoved);
}

void Session::Content::publishStateChange()
{
    const auto state = simulator.state();
    if (std::exchange(publishedState, state) != state) {
        publish(Event::SimulationStateChanged);
    }
}

std::optional<std::vector<Sample>> Session::Content::samplesOf(const NetVoltage& voltage) const
{
    const auto names = schematic::nameNets(schematic.circuit());
    const auto name = names.find(voltage.net);
    if (name == names.end() || name->second == groundNode) {
        return std::nullopt;
    }
    return isActive(simulator.state()) ? simulator.recentValues(name->second) : std::vector<Sample>{};
}

std::optional<std::vector<Sample>> Session::Content::samplesOf(const ComponentCurrent& current) const
{
    const auto* component = findComponent(current.componentId);
    const auto descriptor = component == nullptr ? std::nullopt : resolver.resolve(component->library_id);
    if (!descriptor || !descriptor->current) {
        return std::nullopt;
    }
    return isActive(simulator.state()) ? simulator.recentCurrents(sourceName(*descriptor->current, *component))
                                       : std::vector<Sample>{};
}

double Session::Content::wiperPositionOf(const Component& component) const
{
    const auto moved = movedWipers.find(component.id);
    return moved == movedWipers.end() ? centeredWiper : moved->second;
}

double Session::Content::brightnessOf(const Component& component, const contracts::Light& light) const
{
    if (!isActive(simulator.state())) {
        return 0.0;
    }
    const auto current = simulator.latestCurrent(sourceName(light.source, component));
    return library::brightness(lightOf(component, light), current.value_or(0.0));
}

void Session::Content::edit(const std::string& code, const std::function<void()>& edition)
{
    requireInactive();
    const auto before = schematic.circuit();
    try {
        edition();
    } catch (const schematic::UnknownElement& error) {
        throw Rejection{"unknown_element", error.what()};
    } catch (const schematic::InvalidCircuit& error) {
        throw Rejection{code, error.what()};
    }
    if (schematic.circuit() != before) {
        forgetDeletedInputs();
        publish(Event::CircuitChanged);
    }
}

void Session::Content::requireInactive() const
{
    if (isActive(simulator.state())) {
        throw Rejection{"simulation_active", "the simulation must be stopped first"};
    }
}

std::vector<std::string> Session::Content::compile() const
{
    try {
        return schematic::compileNetlist(schematic.circuit(), resolver);
    } catch (const schematic::InvalidCircuit& error) {
        throw Rejection{"invalid_circuit", error.what()};
    }
}

const Component* Session::Content::findComponent(const std::string& id) const
{
    const auto& components = schematic.circuit().components;
    const auto component = std::ranges::find_if(components, [&](const Component& candidate) {
        return contracts::equalIgnoringCase(candidate.id, id);
    });
    return component == components.end() ? nullptr : &*component;
}

const Component& Session::Content::requireComponent(const std::string& id) const
{
    const auto* component = findComponent(id);
    if (component == nullptr) {
        throw Rejection{"unknown_component", "the component '" + id + "' does not exist"};
    }
    return *component;
}

const Component& Session::Content::requireSwitch(const std::string& id) const
{
    const auto& component = requireComponent(id);
    if (!controlOf(component)) {
        throw Rejection{"not_a_switch", component.reference + " is not a switch"};
    }
    return component;
}

std::optional<std::string> Session::Content::controlOf(const Component& component) const
{
    const auto descriptor = resolver.resolve(component.library_id);
    return descriptor ? descriptor->control : std::nullopt;
}

std::optional<std::string> Session::Content::wiperOf(const Component& component) const
{
    const auto descriptor = resolver.resolve(component.library_id);
    return descriptor ? descriptor->wiper : std::nullopt;
}

void Session::Content::sendWiperOf(const Component& component)
{
    if (const auto wiper = wiperOf(component)) {
        simulator.setInput(sourceName(*wiper, component), wiperPositionOf(component));
    }
}

void Session::Content::operate(const Component& component, bool closed)
{
    if (const auto control = controlOf(component)) {
        simulator.setInput(sourceName(*control, component), closed ? 1.0 : 0.0);
    }
}

void Session::Content::forgetDeletedInputs()
{
    const auto isDeleted = [&](const std::string& id) { return findComponent(id) == nullptr; };
    std::erase_if(closedSwitches, isDeleted);
    std::erase_if(movedWipers, [&](const auto& moved) { return isDeleted(moved.first); });
}

void Session::Content::publish(Event event) const
{
    const auto notified = listeners;
    for (const auto& subscribed : notified) {
        if (const auto listener = subscribed.lock()) {
            (*listener)(event);
        }
    }
}

}
