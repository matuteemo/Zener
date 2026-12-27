#pragma once

#include <zener/contracts/ISimulator.hpp>
#include <zener/contracts/Placeholders.hpp>
#include <zener/contracts/TextComparison.hpp>
#include <zener/library/ComponentLibrary.hpp>
#include <zener/schematic/Connectivity.hpp>
#include <zener/schematic/NetlistCompiler.hpp>
#include <zener/sim/SimClient.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace zener::real_components {

using Node = std::int64_t;
using Parameters = std::map<std::string, double>;
using Trace = std::vector<contracts::Sample>;

struct Part {
    std::string reference;
    std::string libraryId;
    std::vector<Node> nodes;
    Parameters parameters{};
};

struct InputChange {
    double time{};
    std::string source;
    double value{};
};

inline double valueAt(const Trace& trace, double time)
{
    const auto found = std::ranges::find_if(trace, [time](const auto& sample) { return sample.time >= time; });
    if (found == trace.end()) {
        ADD_FAILURE() << "the run has no sample after " << time << " s";
        return std::numeric_limits<double>::quiet_NaN();
    }
    return found->value;
}

inline Trace after(const Trace& trace, double time)
{
    Trace kept;
    std::ranges::copy_if(trace, std::back_inserter(kept), [time](const auto& sample) { return sample.time >= time; });
    if (kept.empty()) {
        ADD_FAILURE() << "the run has no sample after " << time << " s";
        kept.push_back({.time = time, .value = std::numeric_limits<double>::quiet_NaN()});
    }
    return kept;
}

inline double highest(const Trace& trace)
{
    return std::ranges::max_element(trace, {}, &contracts::Sample::value)->value;
}

inline double lowest(const Trace& trace)
{
    return std::ranges::min_element(trace, {}, &contracts::Sample::value)->value;
}

inline double amplitudeAfter(const Trace& trace, double time)
{
    const auto kept = after(trace, time);
    return (highest(kept) - lowest(kept)) / 2.0;
}

inline std::vector<double> risesThrough(const Trace& trace, double level)
{
    std::vector<double> times;
    for (std::size_t index = 1; index < trace.size(); ++index) {
        if (trace[index - 1].value < level && trace[index].value >= level) {
            times.push_back(trace[index].time);
        }
    }
    return times;
}

inline double longestGap(const Trace& trace, double end)
{
    double longest = 0.0;
    double previous = 0.0;
    for (const auto& sample : trace) {
        if (previous >= end) {
            return longest;
        }
        longest = std::max(longest, sample.time - previous);
        previous = sample.time;
    }
    return std::max(longest, end - previous);
}

class CircuitRun : public ::testing::Test {
protected:
    void run(const std::vector<Part>& parts, double seconds, std::vector<InputChange> changes = {},
             double maximumStep = schematic::longestStep)
    {
        const auto circuit = connect(parts);
        nameNodes(parts, circuit);
        sim::SimClient client{ZENER_SPICE_WORKER_PATH, schematic::compileNetlist(circuit, library, maximumStep),
                              ringCapacity};
        const auto deadline = Clock::now() + std::chrono::seconds{60};
        while (reached < seconds && client.state() == sim::ipc::RunState::Running) {
            ASSERT_LT(Clock::now(), deadline) << "only " << reached << " s were simulated";
            collect(client);
            while (!changes.empty() && changes.front().time <= reached) {
                ASSERT_NO_FATAL_FAILURE(apply(client, changes.front(), deadline));
                changes.erase(changes.begin());
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
        ASSERT_GE(reached, seconds) << client.lastError();
        for (const auto& [channel, trace] : traces) {
            ASSERT_LT(longestGap(trace, seconds), 2.0 * maximumStep)
                << channel << " lost samples: " << client.droppedCount() << " were dropped in the run";
        }
    }

    const Trace& voltage(Node node) const
    {
        const auto& name = nodeNames.at(node);
        return find({name, "V(" + name + ")"});
    }

    const Trace& node(const std::string& name) const { return find({name}); }
    const Trace& branch(const std::string& source) const { return find({source + "#branch"}); }

    const Trace& current(const std::string& reference) const { return find({currentSources.at(reference) + "#branch"}); }

private:
    using Clock = std::chrono::steady_clock;

    static constexpr std::size_t ringCapacity = 8 * sim::defaultRingCapacity;

    static std::string nameOf(const sim::SimClient& client, std::uint32_t channelId)
    {
        const auto channel = std::ranges::find(client.channels(), channelId, &sim::ipc::Channel::id);
        return channel == client.channels().end() ? std::string{} : channel->name;
    }

    void collect(sim::SimClient& client)
    {
        for (const auto& sample : client.poll()) {
            const double time = sample.simTimeSeconds - removedDelay;
            traces[nameOf(client, sample.channelId)].push_back({.time = time, .value = sample.value});
            reached = std::max(reached, time);
        }
    }

    void collectWhile(sim::SimClient& client, sim::ipc::RunState state, Clock::time_point deadline)
    {
        while (client.state() == state) {
            ASSERT_LT(Clock::now(), deadline) << "the worker did not pause or resume after " << reached << " s";
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
            collect(client);
        }
    }

    void apply(sim::SimClient& client, const InputChange& change, Clock::time_point deadline)
    {
        client.pause();
        ASSERT_NO_FATAL_FAILURE(collectWhile(client, sim::ipc::RunState::Running, deadline));
        removeSamplesAfter(change.time);
        client.setInput(change.source, change.value);
        client.resume();
        ASSERT_NO_FATAL_FAILURE(collectWhile(client, sim::ipc::RunState::Paused, deadline));
    }

    void removeSamplesAfter(double time)
    {
        const double paused = reached;
        for (auto& [channel, trace] : traces) {
            const auto last = std::ranges::find_if(trace, [time](const auto& sample) { return sample.time >= time; });
            if (last != trace.end()) {
                reached = last->time;
                trace.erase(last + 1, trace.end());
            }
        }
        removedDelay += paused - reached;
    }

    const Trace& find(const std::vector<std::string>& names) const
    {
        for (const auto& [channel, trace] : traces) {
            for (const auto& name : names) {
                if (contracts::equalIgnoringCase(channel, name)) {
                    return trace;
                }
            }
        }
        throw std::runtime_error("the run has no channel " + names.front());
    }

    contracts::Circuit connect(const std::vector<Part>& parts)
    {
        contracts::Circuit circuit;
        for (const auto& part : parts) {
            const auto descriptor = library.resolve(part.libraryId);
            if (!descriptor) {
                throw std::runtime_error("the library has no " + part.libraryId);
            }
            auto parameters = part.parameters;
            parameters.insert(descriptor->parameters.begin(), descriptor->parameters.end());
            auto pins = descriptor->pins;
            for (std::size_t pin = 0; pin < pins.size(); ++pin) {
                pins[pin].position = {.x = part.nodes.at(pin), .y = 0};
            }
            if (descriptor->current) {
                currentSources[part.reference] =
                    contracts::replacePlaceholders(*descriptor->current, [&](std::string_view name) {
                        return name == "ref" ? std::optional{part.reference} : std::nullopt;
                    });
            }
            circuit.components.push_back({.library_id = part.libraryId,
                                          .reference = part.reference,
                                          .parameters = std::move(parameters),
                                          .pins = std::move(pins)});
        }
        const auto reachesTheGround = [](const Part& part) { return std::ranges::count(part.nodes, Node{0}) > 0; };
        if (std::ranges::any_of(parts, reachesTheGround)) {
            circuit.components.push_back(
                {.library_id = "ground", .reference = "GND1", .pins = {{.name = "gnd", .position = {}}}});
        }
        return circuit;
    }

    void nameNodes(const std::vector<Part>& parts, const contracts::Circuit& circuit)
    {
        const auto nets = schematic::findNets(circuit);
        const auto names = schematic::nameNets(circuit);
        for (std::size_t part = 0; part < parts.size(); ++part) {
            for (std::size_t pin = 0; pin < parts[part].nodes.size(); ++pin) {
                nodeNames[parts[part].nodes[pin]] = names.at(nets.componentPins.at(part).at(pin));
            }
        }
    }

    const library::ComponentLibrary library{ZENER_COMPONENTS_DIR};
    std::map<std::string, Trace> traces;
    double reached{0.0};
    double removedDelay{0.0};
    std::map<Node, std::string> nodeNames;
    std::map<std::string, std::string> currentSources;
};

}
