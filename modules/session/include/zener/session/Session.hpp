#pragma once

#include <zener/contracts/IComponentResolver.hpp>
#include <zener/contracts/ISimulator.hpp>
#include <zener/session/ISession.hpp>

#include <functional>
#include <memory>

namespace zener::session {

class Session final : public ISession {
public:
    Session(const contracts::IComponentResolver& resolver, contracts::ISimulator& simulator);
    ~Session() override;

    CommandResult execute(const contracts::Command& command) override;
    void advance() override;

    contracts::Circuit circuit() const override;
    contracts::CircuitNets nets() const override;
    SimulationView simulation() const override;
    std::optional<std::vector<Sample>> samples(const Signal& signal) const override;

    [[nodiscard]] Subscription subscribe(std::function<void(const Event&)> listener) override;

private:
    struct Content;

    std::unique_ptr<Content> content;
};

}
