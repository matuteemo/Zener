#include <zener/sim/SpiceSimulator.hpp>

#include <zener/contracts/TextComparison.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <string_view>
#include <utility>

namespace zener::sim {

namespace {

using contracts::SimulationState;

constexpr std::chrono::milliseconds stopPatience{100};
constexpr std::string_view currentSuffix{"#branch"};
constexpr double bucketSeconds = 0.01;
constexpr double historySeconds = 5.0;
constexpr std::size_t historyLimit = 500;
constexpr double longestFullGap = bucketSeconds / 2.0;

std::string branchOf(std::string_view source)
{
    return std::string(source).append(currentSuffix);
}

std::string numericNodeOf(std::string_view name)
{
    return "V(" + std::string(name) + ")";
}

std::string channelOf(const contracts::FullSignal& signal)
{
    if (signal.isCurrent) {
        return branchOf(signal.name);
    }
    const bool isNumeric = signal.name.find_first_not_of("0123456789") == std::string::npos;
    return isNumeric ? numericNodeOf(signal.name) : signal.name;
}

std::vector<std::string> channelsOf(const std::vector<contracts::FullSignal>& signals)
{
    std::vector<std::string> channels;
    std::ranges::transform(signals, std::back_inserter(channels), channelOf);
    return channels;
}

ipc::Quantity quantityOf(const std::string& name)
{
    if (name == "voltage") {
        return ipc::Quantity::Voltage;
    }
    return name == "current" ? ipc::Quantity::Current : ipc::Quantity::Power;
}

ipc::Limit protocolLimit(const contracts::WatchedLimit& watched)
{
    return {.quantity = quantityOf(watched.quantity),
            .signal = watched.signal,
            .reference = watched.reference,
            .maximum = watched.maximum,
            .eitherSign = watched.eitherSign};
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

void SpiceSimulator::setLimits(const std::vector<contracts::WatchedLimit>& watched)
{
    limits.clear();
    std::ranges::transform(watched, std::back_inserter(limits), protocolLimit);
}

void SpiceSimulator::start(const std::vector<std::string>& netlist)
{
    auto launched = std::make_unique<SimClient>(
        workerPath, netlist, defaultRingCapacity, std::vector<std::string>{}, ipc::Mode::Accurate,
        Streaming{.reducedInterval = bucketSeconds, .fullChannels = channelsOf(fullSignals)}, limits);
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
        stream = {};
        knownDrops = 0;
    }
}

void SpiceSimulator::setInput(std::string_view source, double value)
{
    if (client) {
        client->setInput(source, value);
    }
}

void SpiceSimulator::setFullSignals(const std::vector<contracts::FullSignal>& chosen)
{
    if (chosen == fullSignals) {
        return;
    }
    fullSignals = chosen;
    if (client) {
        client->setFullChannels(channelsOf(fullSignals));
    }
}

contracts::FullStream SpiceSimulator::takeFullStream()
{
    return std::exchange(stream, {});
}

std::vector<contracts::LimitExcess> SpiceSimulator::takeExcesses()
{
    std::vector<contracts::LimitExcess> excesses;
    if (client) {
        for (const auto& overload : client->takeOverloads()) {
            excesses.push_back({.limit = overload.limit, .time = overload.timeSeconds, .value = overload.value});
        }
    }
    return excesses;
}

void SpiceSimulator::advance()
{
    if (client) {
        const auto samples = client->poll();
        const auto chosen = fullSignalsById();
        for (const auto& received : samples) {
            const contracts::Sample sample{.time = received.simTimeSeconds, .value = received.value};
            auto& history = histories[received.channelId];
            const bool isReduced = !history.empty() && sample.time - history.back().time > longestFullGap;
            record(sample, history);
            if (const auto signal = chosen.find(received.channelId); signal != chosen.end() && !isReduced) {
                stream.samples[signal->second].push_back(sample);
            }
        }
        stream.isIncomplete |= std::exchange(knownDrops, client->droppedCount()) != client->droppedCount();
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

std::unordered_map<std::uint32_t, contracts::FullSignal> SpiceSimulator::fullSignalsById() const
{
    std::unordered_map<std::uint32_t, contracts::FullSignal> signals;
    for (const auto& signal : fullSignals) {
        const auto name = channelOf(signal);
        const auto channel = std::ranges::find_if(client->channels(), [&](const auto& candidate) {
            return contracts::equalIgnoringCase(candidate.name, name);
        });
        if (channel != client->channels().end()) {
            signals.emplace(channel->id, signal);
        }
    }
    return signals;
}

const SpiceSimulator::History* SpiceSimulator::historyOf(std::string_view channel) const
{
    if (!client) {
        return nullptr;
    }
    const auto& channels = client->channels();
    const auto numericNode = numericNodeOf(channel);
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
