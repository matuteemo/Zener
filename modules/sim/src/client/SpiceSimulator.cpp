#include <zener/sim/SpiceSimulator.hpp>

#include <algorithm>
#include <chrono>
#include <utility>

namespace zener::sim {

namespace {

using contracts::SimulationState;

constexpr std::chrono::milliseconds stopPatience{100};
constexpr std::string_view currentSuffix{"#branch"};

char lowercase(char letter)
{
    return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;
}

bool equalIgnoringCase(std::string_view left, std::string_view right)
{
    return std::ranges::equal(left, right, {}, lowercase, lowercase);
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
        latestValues.clear();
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
            latestValues[sample.channelId] = sample.value;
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
    if (!client) {
        return std::nullopt;
    }
    const auto& channels = client->channels();
    const auto named = std::ranges::find_if(
        channels, [channel](const auto& candidate) { return equalIgnoringCase(candidate.name, channel); });
    if (named == channels.end()) {
        return std::nullopt;
    }
    const auto latest = latestValues.find(named->id);
    return latest == latestValues.end() ? std::nullopt : std::optional(latest->second);
}

std::optional<double> SpiceSimulator::latestCurrent(std::string_view source) const
{
    return latestValue(std::string(source).append(currentSuffix));
}

std::optional<pid_t> SpiceSimulator::workerPid() const
{
    return client ? std::optional(client->workerPid()) : std::nullopt;
}

}
