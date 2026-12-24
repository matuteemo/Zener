#pragma once

#include <zener/contracts/ISimulator.hpp>
#include <zener/sim/SimClient.hpp>

#include <sys/types.h>

#include <cstdint>
#include <deque>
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

    void setLimits(const std::vector<contracts::WatchedLimit>& watched) override;
    void start(const std::vector<std::string>& netlist) override;
    void pause() override;
    void resume() override;
    void stop() override;
    void setInput(std::string_view source, double value) override;
    void setFullSignals(const std::vector<contracts::FullSignal>& chosen) override;
    void advance() override;
    contracts::FullStream takeFullStream() override;
    std::vector<contracts::LimitExcess> takeExcesses() override;

    contracts::SimulationState state() const override;
    double percentRealTime() const override;
    std::string lastError() const override;
    std::optional<double> latestValue(std::string_view channel) const override;
    std::optional<double> latestCurrent(std::string_view source) const override;
    std::vector<contracts::Sample> recentValues(std::string_view channel) const override;
    std::vector<contracts::Sample> recentCurrents(std::string_view source) const override;

    std::optional<pid_t> workerPid() const;

private:
    using History = std::deque<contracts::Sample>;

    std::unordered_map<std::uint32_t, contracts::FullSignal> fullSignalsById() const;
    const History* historyOf(std::string_view channel) const;

    std::filesystem::path workerPath;
    std::unique_ptr<SimClient> client;
    std::unordered_map<std::uint32_t, History> histories;
    std::vector<contracts::FullSignal> fullSignals;
    std::vector<ipc::Limit> limits;
    contracts::FullStream stream;
    std::uint64_t knownDrops{0};
    bool pauseRequested{false};
};

}
