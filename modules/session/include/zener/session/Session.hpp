#pragma once

#include <zener/contracts/IComponentResolver.hpp>
#include <zener/contracts/IProjectStore.hpp>
#include <zener/contracts/ISimulator.hpp>
#include <zener/session/ISession.hpp>

#include <functional>
#include <memory>

namespace zener::session {

class Session final : public ISession {
public:
    Session(const contracts::IComponentResolver& resolver, contracts::ISimulator& simulator,
            contracts::IProjectStore& store);
    ~Session() override;

    CommandResult execute(const contracts::Command& command) override;
    void advance() override;
    void takeAsInitialState();

    contracts::Circuit circuit() const override;
    contracts::CircuitNets nets() const override;
    SimulationView simulation() const override;
    std::vector<Overload> overloads() const override;
    ProjectView project() const override;
    std::optional<std::vector<Sample>> samples(const Signal& signal) const override;

    std::optional<contracts::OscilloscopeSettings> oscilloscopeSettings(const std::string& id) const override;
    std::optional<instruments::OscilloscopeView> oscilloscopeView(const std::string& id,
                                                                  std::size_t columns) const override;
    std::optional<ChannelSpectra> oscilloscopeSpectra(const std::string& id) const override;
    std::optional<contracts::MultimeterSettings> multimeterSettings(const std::string& id) const override;
    std::optional<instruments::MultimeterReading> multimeterReading(const std::string& id) const override;

    [[nodiscard]] Subscription subscribe(std::function<void(const Event&)> listener) override;

private:
    struct Content;

    std::unique_ptr<Content> content;
};

}
