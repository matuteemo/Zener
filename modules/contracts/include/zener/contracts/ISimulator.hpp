#pragma once

#include <zener/contracts/WatchedLimit.hpp>

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace zener::contracts {

enum class SimulationState { Stopped, Running, Paused, Failed };

struct Sample {
    double time{};
    double value{};

    bool operator==(const Sample&) const = default;
};

struct FullSignal {
    std::string name{};
    bool isCurrent{};

    auto operator<=>(const FullSignal&) const = default;
};

struct FullStream {
    std::map<FullSignal, std::vector<Sample>> samples{};
    bool isIncomplete{};
};

class ISimulator {
public:
    virtual ~ISimulator() = default;

    virtual void setLimits(const std::vector<WatchedLimit>& watched) = 0;
    virtual void start(const std::vector<std::string>& netlist) = 0;
    virtual void pause() = 0;
    virtual void resume() = 0;
    virtual void stop() = 0;
    virtual void setInput(std::string_view source, double value) = 0;
    virtual void setFullSignals(const std::vector<FullSignal>& chosen) = 0;
    virtual void advance() = 0;
    virtual FullStream takeFullStream() = 0;
    virtual std::vector<LimitExcess> takeExcesses() = 0;

    virtual SimulationState state() const = 0;
    virtual double percentRealTime() const = 0;
    virtual std::string lastError() const = 0;
    virtual std::optional<double> latestValue(std::string_view channel) const = 0;
    virtual std::optional<double> latestCurrent(std::string_view source) const = 0;
    virtual std::vector<Sample> recentValues(std::string_view channel) const = 0;
    virtual std::vector<Sample> recentCurrents(std::string_view source) const = 0;
};

}
