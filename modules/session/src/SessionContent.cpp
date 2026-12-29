#include "SessionContent.hpp"

#include "ComponentNames.hpp"

#include <zener/contracts/TextComparison.hpp>
#include <zener/instruments/Settings.hpp>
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
                          contracts::ISimulator& usedSimulator, contracts::IProjectStore& usedStore)
    : resolver{componentResolver}, simulator{usedSimulator}, store{usedStore}, schematic{componentResolver},
      bench{componentResolver, usedSimulator},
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
    const auto movement = [&] { schematic.move(command); };
    if (nameOnlyProbes(command.element_ids)) {
        change("invalid_circuit", movement);
    } else {
        edit("invalid_circuit", movement);
    }
}

void Session::Content::apply(const contracts::MoveWireEnd& command)
{
    edit("invalid_circuit", [&] { schematic.move(command); });
}

void Session::Content::apply(const contracts::DeleteElements& command)
{
    const auto deletion = [&] { schematic.remove(command); };
    if (nameOnlyProbes(command.element_ids)) {
        change("invalid_circuit", deletion);
    } else {
        edit("invalid_circuit", deletion);
    }
}

void Session::Content::apply(const contracts::SetParameters& command)
{
    edit("invalid_component", [&] { schematic.change(command); });
}

void Session::Content::apply(const contracts::StartSimulation&)
{
    requireInactive();
    const auto netlist = compile();
    auto watched = schematic::compileLimits(schematic.circuit(), resolver);
    bench.prepareRun(schematic.circuit());
    simulator.setLimits(watched);
    try {
        simulator.start(netlist);
    } catch (const std::system_error& error) {
        bench.stop();
        throw Rejection{"simulator_unavailable", error.what()};
    }
    limits = std::move(watched);
    excesses.clear();
    for (const auto& component : schematic.circuit().components) {
        if (closedSwitches.contains(component.id)) {
            operate(component, true);
        }
        sendWiperOf(component);
    }
    bench.sendTestSources();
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
    bench.stop();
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
    if (command.position == centeredWiper) {
        movedWipers.erase(component.id);
    } else {
        movedWipers[component.id] = command.position;
    }
    sendWiperOf(component);
    publish(Event::WiperMoved);
}

void Session::Content::apply(const contracts::ConfigureOscilloscope& command)
{
    const auto& component = requireComponent(command.component_id);
    const auto settings = bench.oscilloscopeSettings(component);
    if (!settings) {
        throw Rejection{"not_an_oscilloscope", component.reference + " is not an oscilloscope"};
    }
    requireOneSource(command.settings.channel_1);
    requireOneSource(command.settings.channel_2);
    configure(command, *settings);
}

void Session::Content::apply(const contracts::ConfigureMultimeter& command)
{
    const auto& component = requireComponent(command.component_id);
    const auto settings = bench.multimeterSettings(component);
    if (!settings) {
        throw Rejection{"not_a_multimeter", component.reference + " is not a multimeter"};
    }
    requireOneSource(command.settings);
    requireProbeFor(command.settings);
    configure(command, *settings);
}

void Session::Content::apply(const contracts::PlaceProbe& command)
{
    change("invalid_probe", [&] { schematic.place(command); });
}

void Session::Content::apply(const contracts::MoveProbe& command)
{
    change("invalid_probe", [&] { schematic.move(command); });
}

void Session::Content::apply(const contracts::SetProbeLabel& command)
{
    change("invalid_probe", [&] { schematic.change(command); });
}

template <typename Configuration, typename Settings>
void Session::Content::configure(const Configuration& command, const Settings& currentSettings)
{
    if (command.settings == currentSettings) {
        return;
    }
    auto before = currentState();
    try {
        instruments::validate(command.settings);
        schematic.configure(command);
    } catch (const instruments::InvalidSettings& error) {
        throw Rejection{"invalid_setting", error.what()};
    } catch (const schematic::InvalidCircuit& error) {
        throw Rejection{"invalid_setting", error.what()};
    }
    const auto& component = requireComponent(command.component_id);
    history.addSettings(std::move(before), component.id);
    if (hasSettingsOfTheLastStep(component)) {
        history.removeSettings();
    }
    if (isActive(simulator.state())) {
        bench.configure(schematic.circuit(), component);
    }
    publish(Event::InstrumentChanged);
}

bool Session::Content::hasSettingsOfTheLastStep(const contracts::Component& instrument) const
{
    const auto& components = history.previous()->circuit.components;
    const auto& before = *std::ranges::find(components, instrument.id, &contracts::Component::id);
    return bench.oscilloscopeSettings(before) == bench.oscilloscopeSettings(instrument) &&
           bench.multimeterSettings(before) == bench.multimeterSettings(instrument);
}

template <typename Channel>
void Session::Content::requireOneSource(const Channel& channel) const
{
    if (channel.probe_id && channel.source) {
        throw Rejection{"invalid_setting", "'probe_id' and 'source' cannot be chosen together"};
    }
    if (channel.probe_id && findProbe(*channel.probe_id) == nullptr) {
        throw Rejection{"invalid_setting", "the 'probe_id' '" + *channel.probe_id + "' does not exist"};
    }
    requireSource(channel.source);
}

void Session::Content::requireProbeFor(const contracts::MultimeterSettings& settings) const
{
    if (!settings.probe_id) {
        return;
    }
    const std::string measured = findProbe(*settings.probe_id)->target ? "current" : "voltage";
    if (settings.function != measured) {
        throw Rejection{"invalid_setting",
                        "the 'probe_id' names a " + measured + " probe, which cannot measure a " + settings.function};
    }
}

void Session::Content::requireSource(const std::optional<contracts::ChannelSource>& source) const
{
    if (!source) {
        return;
    }
    const auto* component = findComponent(source->component_id);
    if (component == nullptr) {
        throw Rejection{"invalid_setting", "the 'source' component '" + source->component_id + "' does not exist"};
    }
    if (source->pin && std::ranges::find(component->pins, *source->pin, &contracts::Pin::name) == component->pins.end()) {
        throw Rejection{"invalid_setting",
                        "the 'source' pin '" + *source->pin + "' does not exist in " + component->reference};
    }
    const auto descriptor = resolver.resolve(component->library_id);
    if (!source->pin && (!descriptor || !descriptor->current)) {
        throw Rejection{"invalid_setting", "the 'source' " + component->reference + " measures no current"};
    }
}

void Session::Content::publishStateChange()
{
    const auto state = simulator.state();
    if (std::exchange(publishedState, state) != state) {
        publish(Event::SimulationStateChanged);
    }
}

void Session::Content::advanceInstruments()
{
    if (!isActive(simulator.state())) {
        bench.stop();
        return;
    }
    if (bench.advance()) {
        publish(Event::SpectrumReady);
    }
}

void Session::Content::collectOverloads()
{
    bool changed = false;
    for (const auto& excess : simulator.takeExcesses()) {
        if (excess.limit >= limits.size()) {
            continue;
        }
        const auto [known, isNew] = excesses.try_emplace(excess.limit, excess);
        changed = changed || isNew || excess.value > known->second.value;
        known->second.value = std::max(known->second.value, excess.value);
    }
    if (changed) {
        publish(Event::OverloadsChanged);
    }
}

std::vector<Overload> Session::Content::overloads() const
{
    std::vector<Overload> found;
    for (const auto& [index, excess] : excesses) {
        const auto& limit = limits.at(index);
        found.push_back({.componentId = limit.componentId,
                         .name = limit.name,
                         .quantity = limit.quantity,
                         .maximum = limit.maximum,
                         .highest = excess.value,
                         .firstTime = excess.time});
    }
    return found;
}

std::optional<std::vector<Sample>> Session::Content::samplesOf(const NetVoltage& voltage) const
{
    const auto names = schematic::nameNets(schematic.circuit());
    const auto name = names.find(voltage.net);
    if (name == names.end() || name->second == groundNode ||
        schematic::findGroundedNets(schematic.circuit(), resolver).contains(voltage.net)) {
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
    change(code, edition);
}

void Session::Content::change(const std::string& code, const std::function<void()>& edition)
{
    auto before = currentState();
    try {
        edition();
    } catch (const schematic::UnknownElement& error) {
        throw Rejection{"unknown_element", error.what()};
    } catch (const schematic::InvalidCircuit& error) {
        throw Rejection{code, error.what()};
    }
    if (schematic.circuit() != before.circuit) {
        history.addChange(std::move(before));
        forgetDeletedComponents();
        if (isActive(simulator.state())) {
            bench.observe(schematic.circuit());
        }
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
        return schematic::compileNetlist(schematic.circuit(), resolver,
                                         bench.maximumStep(schematic.circuit()));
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

const contracts::Probe* Session::Content::findProbe(const std::string& id) const
{
    const auto& probes = schematic.circuit().probes;
    if (!probes) {
        return nullptr;
    }
    const auto probe = std::ranges::find_if(
        *probes, [&](const contracts::Probe& candidate) { return contracts::equalIgnoringCase(candidate.id, id); });
    return probe == probes->end() ? nullptr : &*probe;
}

bool Session::Content::nameOnlyProbes(const std::vector<std::string>& ids) const
{
    return !ids.empty() && std::ranges::all_of(ids, [&](const auto& id) { return findProbe(id) != nullptr; });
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

void Session::Content::forgetDeletedComponents()
{
    const auto isDeleted = [&](const std::string& id) { return findComponent(id) == nullptr; };
    std::erase_if(closedSwitches, isDeleted);
    std::erase_if(movedWipers, [&](const auto& moved) { return isDeleted(moved.first); });
    std::erase_if(excesses, [&](const auto& known) { return isDeleted(limits.at(known.first).componentId); });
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
