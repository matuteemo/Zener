#include <zener/sim/SpiceSimulator.hpp>

#include <zener/contracts/TextComparison.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <utility>

namespace zener::sim {

namespace {

using contracts::SimulationState;

constexpr std::chrono::milliseconds stopPatience{100};
constexpr std::string_view currentSuffix{"#branch"};
constexpr double bucketSeconds = 0.01;
constexpr double historySeconds = 5.0;
constexpr std::size_t historyLimit = 500;

std::string branchOf(std::string_view source)
{
    return std::string(source).append(currentSuffix);
}

double bucketOf(double time)
{
    return std::floor(time / bucketSeconds);
}

void record(contracts::Sample sample, std::deque<contracts::Sample>& history)
{
    if (!history.empty() && bucketOf(history.back().time) == bucketOf(sample.time)) {
        history.back() = sample;
        return;
    }
    history.push_back(sample);
    while (history.size() > historyLimit || history.front().time < sample.time - historySeconds) {
        history.pop_front();
    }
}

}

SpiceSimulator::SpiceSimulator(std::filesystem::path worker) : workerPath(std::move(worker)) {}

SpiceSimulator::~SpiceSimulator()
{
    SpiceSimulator::stop();
}

void SpiceSimulator::start(const std::vector<std::string>& netlist)
{
    auto launched = std::make_unique<SimClient>(workerPath, netlist);
    stop();
    client = std::move(launched);
    pauseRequested = false;
}

void SpiceSimulator::pause()
{
    if (client) {
        client->pause();
        pauseRequested = true;
    }
}

void SpiceSimulator::resume()
{
    if (client) {
        client->resume();
        pauseRequested = false;
    }
}

void SpiceSimulator::stop()
{
    if (client) {
        client->stop(stopPatience);
        client.reset();
        histories.clear();
    }
}

void SpiceSimulator::setInput(std::string_view source, double value)
{
    if (client) {
        client->setInput(source, value);
    }
}

void SpiceSimulator::advance()
{
    if (client) {
        for (const auto& sample : client->poll()) {
            record({.time = sample.simTimeSeconds, .value = sample.value}, histories[sample.channelId]);
        }
    }
}

SimulationState SpiceSimulator::state() const
{
    if (!client || client->state() == ipc::RunState::Idle) {
        return SimulationState::Stopped;
    }
    if (client->state() == ipc::RunState::Error) {
        return SimulationState::Failed;
    }
    return pauseRequested ? SimulationState::Paused : SimulationState::Running;
}

double SpiceSimulator::percentRealTime() const
{
    return state() == SimulationState::Running ? client->percentRealTime() : 0.0;
}

std::string SpiceSimulator::lastError() const
{
    return client ? client->lastError() : std::string{};
}

std::optional<double> SpiceSimulator::latestValue(std::string_view channel) const
{
    const auto* history = historyOf(channel);
    return history == nullptr ? std::nullopt : std::optional(history->back().value);
}

std::optional<double> SpiceSimulator::latestCurrent(std::string_view source) const
{
    return latestValue(branchOf(source));
}

std::vector<contracts::Sample> SpiceSimulator::recentValues(std::string_view channel) const
{
    const auto* history = historyOf(channel);
    return history == nullptr ? std::vector<contracts::Sample>{} : std::vector(history->begin(), history->end());
}

std::vector<contracts::Sample> SpiceSimulator::recentCurrents(std::string_view source) const
{
    return recentValues(branchOf(source));
}

std::optional<pid_t> SpiceSimulator::workerPid() const
{
    return client ? std::optional(client->workerPid()) : std::nullopt;
}

const SpiceSimulator::History* SpiceSimulator::historyOf(std::string_view channel) const
{
    if (!client) {
        return nullptr;
    }
    const auto& channels = client->channels();
    const auto numericNode = "V(" + std::string(channel) + ")";
    const auto named = std::ranges::find_if(channels, [&](const auto& candidate) {
        return contracts::equalIgnoringCase(candidate.name, channel)
               || contracts::equalIgnoringCase(candidate.name, numericNode);
    });
    if (named == channels.end()) {
        return nullptr;
    }
    const auto history = histories.find(named->id);
    return history == histories.end() ? nullptr : &history->second;
}

}
