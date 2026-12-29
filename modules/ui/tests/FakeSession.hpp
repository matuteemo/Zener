#pragma once

#include <zener/session/ISession.hpp>

#include <gmock/gmock.h>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace zener::ui::samples {

inline contracts::Point at(std::int64_t column, std::int64_t row)
{
    return {.x = column * 2540000, .y = row * 2540000};
}

inline const contracts::Point switchBody = at(2, -2);

class FakeSession : public session::ISession {
public:
    FakeSession()
    {
        using ::testing::_;
        ON_CALL(*this, execute(_)).WillByDefault([this](const contracts::Command& command) {
            executed.push_back(command);
            return nextResult;
        });
        ON_CALL(*this, circuit()).WillByDefault([this] { return shownCircuit; });
        ON_CALL(*this, nets()).WillByDefault([this] { return shownNets; });
        ON_CALL(*this, simulation()).WillByDefault([this] { return view; });
        ON_CALL(*this, overloads()).WillByDefault([this] { return activeOverloads; });
        ON_CALL(*this, project()).WillByDefault([this] { return projectView; });
        ON_CALL(*this, samples(_)).WillByDefault([this](const session::Signal& signal) { return historyOf(signal); });
        ON_CALL(*this, subscribe(_)).WillByDefault([this](std::function<void(const session::Event&)> listener) {
            const auto shared = std::make_shared<std::function<void(const session::Event&)>>(std::move(listener));
            listeners.push_back(shared);
            return session::Subscription(shared);
        });
        loadSampleCircuit();
    }

    MOCK_METHOD(session::CommandResult, execute, (const contracts::Command&), (override));
    MOCK_METHOD(void, advance, (), (override));
    MOCK_METHOD(contracts::Circuit, circuit, (), (const, override));
    MOCK_METHOD(contracts::CircuitNets, nets, (), (const, override));
    MOCK_METHOD(session::SimulationView, simulation, (), (const, override));
    MOCK_METHOD(std::vector<session::Overload>, overloads, (), (const, override));
    MOCK_METHOD(session::ProjectView, project, (), (const, override));
    MOCK_METHOD(std::optional<std::vector<session::Sample>>, samples, (const session::Signal&), (const, override));
    MOCK_METHOD(std::optional<contracts::OscilloscopeSettings>, oscilloscopeSettings, (const std::string&),
                (const, override));
    MOCK_METHOD(std::optional<instruments::OscilloscopeView>, oscilloscopeView, (const std::string&, std::size_t),
                (const, override));
    MOCK_METHOD(std::optional<session::ChannelSpectra>, oscilloscopeSpectra, (const std::string&), (const, override));
    MOCK_METHOD(std::optional<contracts::MultimeterSettings>, multimeterSettings, (const std::string&),
                (const, override));
    MOCK_METHOD(std::optional<instruments::MultimeterReading>, multimeterReading, (const std::string&),
                (const, override));
    MOCK_METHOD(session::Subscription, subscribe, (std::function<void(const session::Event&)>), (override));

    void publish(session::Event event)
    {
        const auto current = listeners;
        for (const auto& listener : current) {
            if (const auto active = listener.lock()) {
                (*active)(event);
            }
        }
    }

    void changeTo(contracts::SimulationState state)
    {
        view.state = state;
        publish(session::Event::SimulationStateChanged);
    }

    void setProject(session::ProjectView next)
    {
        projectView = std::move(next);
        publish(session::Event::ProjectChanged);
    }

    void removeComponent(const std::string& id, std::vector<std::vector<std::size_t>> newNets, std::size_t newGround)
    {
        std::erase_if(shownCircuit.components, [&](const auto& component) { return component.id == id; });
        shownNets = {.componentPins = std::move(newNets), .wires = {newGround}};
        groundNet = newGround;
        publish(session::Event::CircuitChanged);
    }

    std::vector<contracts::Command> executed;
    session::CommandResult nextResult;
    session::SimulationView view{.switchClosed = {{"S1", false}}, .brightness = {{"D1", 0.0}}};
    session::ProjectView projectView{};
    std::vector<session::Overload> activeOverloads;
    contracts::Circuit shownCircuit;
    contracts::CircuitNets shownNets;
    std::size_t groundNet{1};
    std::map<std::size_t, std::vector<session::Sample>> voltages;
    std::map<std::string, std::vector<session::Sample>> currents;

private:
    static contracts::Component part(std::string id, std::string libraryId, contracts::Point position,
                                     std::vector<contracts::Pin> pins,
                                     std::map<std::string, double> parameters = {})
    {
        return {.id = id,
                .library_id = std::move(libraryId),
                .reference = std::move(id),
                .position = position,
                .parameters = std::move(parameters),
                .pins = std::move(pins)};
    }

    void loadSampleCircuit()
    {
        shownCircuit = {
            .components = {part("V1", "dc_source", at(0, 0),
                                {{.name = "positive", .position = at(0, -2)}, {.name = "negative", .position = at(0, 2)}},
                                {{"voltage", 5.0}}),
                           part("GND1", "ground", at(0, 2), {{.name = "gnd", .position = at(0, 2)}}),
                           part("S1", "switch", switchBody,
                                {{.name = "1", .position = at(0, -2)}, {.name = "2", .position = at(4, -2)}}),
                           part("R1", "resistor", at(6, -2),
                                {{.name = "1", .position = at(4, -2)}, {.name = "2", .position = at(8, -2)}},
                                {{"resistance", 220.0}}),
                           part("D1", "led", at(10, -2),
                                {{.name = "anode", .position = at(8, -2)}, {.name = "cathode", .position = at(12, -2)}})},
            .wires = {{.id = "W1", .points = {at(12, -2), at(12, 2), at(0, 2)}}}};
        shownNets = {.componentPins = {{0, 1}, {1}, {0, 4}, {4, 6}, {6, 1}}, .wires = {1}};
    }

    std::optional<std::vector<session::Sample>> historyOf(const session::Signal& signal) const
    {
        if (const auto* voltage = std::get_if<session::NetVoltage>(&signal)) {
            const auto isKnown = std::ranges::any_of(shownNets.componentPins, [&](const auto& pins) {
                return std::ranges::find(pins, voltage->net) != pins.end();
            });
            if (!isKnown || voltage->net == groundNet) {
                return std::nullopt;
            }
            const auto found = voltages.find(voltage->net);
            return found == voltages.end() ? std::vector<session::Sample>{} : found->second;
        }
        const auto& id = std::get<session::ComponentCurrent>(signal).componentId;
        const auto component = std::ranges::find(shownCircuit.components, id, &contracts::Component::id);
        if (component == shownCircuit.components.end() || component->pins.size() != 2U) {
            return std::nullopt;
        }
        const auto found = currents.find(id);
        return found == currents.end() ? std::vector<session::Sample>{} : found->second;
    }

    std::vector<std::weak_ptr<std::function<void(const session::Event&)>>> listeners;
};

}
