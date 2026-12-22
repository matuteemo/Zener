#pragma once

#include <zener/contracts/ISimulator.hpp>
#include <zener/sim/SimClient.hpp>

#include <sys/types.h>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace zener::sim {

class SpiceSimulator : public contracts::ISimulator {
public:
    explicit SpiceSimulator(std::filesystem::path worker);
    ~SpiceSimulator() override;

    void start(const std::vector<std::string>& netlist) override;
    void pause() override;
    void resume() override;
    void stop() override;
    void setInput(std::string_view source, double value) override;
    void advance() override;

    contracts::SimulationState state() const override;
    double percentRealTime() const override;
    std::string lastError() const override;
    std::optional<double> latestValue(std::string_view channel) const override;
    std::optional<double> latestCurrent(std::string_view source) const override;

    std::optional<pid_t> workerPid() const;

private:
    std::filesystem::path workerPath;
    std::unique_ptr<SimClient> client;
    std::unordered_map<std::uint32_t, double> latestValues;
    bool pauseRequested{false};
};

}
