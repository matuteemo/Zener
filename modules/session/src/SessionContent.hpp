#pragma once

#include "History.hpp"
#include "InstrumentBench.hpp"

#include <zener/schematic/Schematic.hpp>
#include <zener/session/Session.hpp>

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace zener::session {

using Listener = std::function<void(const Event&)>;

struct Rejection {
    std::string code;
    std::string message;
};

struct OpenFolder {
    std::string path{};
    contracts::ProjectLock lock{};
    contracts::ProjectFiles files{};
};

struct SavedState {
    contracts::Circuit circuit{};
    contracts::ProjectSettings settings{.format_version = 1};

    bool operator==(const SavedState&) const = default;
};

struct Session::Content {
    Content(const contracts::IComponentResolver& componentResolver, contracts::ISimulator& usedSimulator,
            contracts::IProjectStore& usedStore);

    void apply(const contracts::PlaceComponent& command);
    void apply(const contracts::AddWire& command);
    void apply(const contracts::MoveElements& command);
    void apply(const contracts::MoveWireEnd& command);
    void apply(const contracts::DeleteElements& command);
    void apply(const contracts::SetParameters& command);
    void apply(const contracts::StartSimulation& command);
    void apply(const contracts::PauseSimulation& command);
    void apply(const contracts::ResumeSimulation& command);
    void apply(const contracts::StopSimulation& command);
    void apply(const contracts::SetSwitch& command);
    void apply(const contracts::SetWiper& command);
    void apply(const contracts::ConfigureOscilloscope& command);
    void apply(const contracts::ConfigureMultimeter& command);
    void apply(const contracts::PlaceProbe& command);
    void apply(const contracts::MoveProbe& command);
    void apply(const contracts::SetProbeLabel& command);
    void apply(const contracts::Undo& command);
    void apply(const contracts::Redo& command);
    void apply(const contracts::NewProject& command);
    void apply(const contracts::OpenProject& command);
    void apply(const contracts::SaveProject& command);

    void takeAsInitialState();
    void publishStateChange();
    void publishProjectChange();
    void advanceInstruments();
    void collectOverloads();
    std::vector<Overload> overloads() const;
    ProjectView project() const;
    const contracts::Component* findComponent(const std::string& id) const;
    std::optional<std::vector<Sample>> samplesOf(const NetVoltage& voltage) const;
    std::optional<std::vector<Sample>> samplesOf(const ComponentCurrent& current) const;
    double wiperPositionOf(const contracts::Component& component) const;
    double brightnessOf(const contracts::Component& component, const contracts::Light& light) const;

    const contracts::IComponentResolver& resolver;
    contracts::ISimulator& simulator;
    contracts::IProjectStore& store;
    schematic::Schematic schematic;
    InstrumentBench bench;
    contracts::SimulationState publishedState;
    std::set<std::string> closedSwitches{};
    std::map<std::string, double> movedWipers{};
    std::vector<std::weak_ptr<const Listener>> listeners{};

private:
    History history{};
    ProjectView publishedProject{};
    std::optional<OpenFolder> openFolder{};
    SavedState saved{};
    std::vector<contracts::WatchedLimit> limits{};
    std::map<std::size_t, contracts::LimitExcess> excesses{};

    template <typename Configuration, typename Settings>
    void configure(const Configuration& command, const Settings& currentSettings);
    bool hasSettingsOfTheLastStep(const contracts::Component& instrument) const;
    template <typename Channel>
    void requireOneSource(const Channel& channel) const;
    void requireSource(const std::optional<contracts::ChannelSource>& source) const;
    void requireProbeFor(const contracts::MultimeterSettings& settings) const;
    const contracts::Probe* findProbe(const std::string& id) const;
    bool nameOnlyProbes(const std::vector<std::string>& ids) const;
    void edit(const std::string& code, const std::function<void()>& edition);
    void change(const std::string& code, const std::function<void()>& edition);
    void requireInactive() const;
    CircuitState currentState() const;
    void restore(const CircuitState& target);
    void requireNoOutsideChanges() const;
    contracts::ProjectSettings projectSettings() const;
    void load(const contracts::Circuit& circuit, const contracts::ProjectSettings& settings);
    void replaceProject(const contracts::Circuit& circuit, const contracts::ProjectSettings& settings,
                        std::optional<OpenFolder> folder);
    std::vector<std::string> compile() const;
    const contracts::Component& requireComponent(const std::string& id) const;
    const contracts::Component& requireSwitch(const std::string& id) const;
    std::optional<std::string> controlOf(const contracts::Component& component) const;
    std::optional<std::string> wiperOf(const contracts::Component& component) const;
    void operate(const contracts::Component& component, bool closed);
    void sendWiperOf(const contracts::Component& component);
    void forgetDeletedComponents();
    void publish(Event event) const;
};

}
