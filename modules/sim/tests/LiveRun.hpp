#pragma once

#include <zener/sim/SimClient.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <numbers>
#include <string>
#include <thread>
#include <vector>

namespace zener::sim::test {

using Clock = std::chrono::steady_clock;
using Samples = std::vector<ipc::StreamSample>;

inline constexpr std::chrono::seconds patience{10};

inline std::vector<std::string> referenceNetlist(const std::string& circuit, const std::string& analysis,
                                                 const std::vector<std::string>& options = {})
{
    std::ifstream stream(std::filesystem::path(ZENER_REFERENCE_CIRCUITS_DIR) / circuit);
    std::vector<std::string> netlist;
    for (std::string line; std::getline(stream, line);) {
        if (!line.starts_with(".tran") && line != ".end") {
            netlist.push_back(line);
        }
    }
    netlist.insert(netlist.end(), options.begin(), options.end());
    netlist.push_back(analysis);
    netlist.push_back(".end");
    return netlist;
}

inline std::vector<std::string> extendedLadderNetlist(int extraDecades, const std::string& analysis)
{
    std::vector<std::string> extension;
    std::string previous = "tail";
    for (int decade = 0; decade < extraDecades; ++decade) {
        const std::string next = "e" + std::to_string(decade);
        extension.push_back("XE" + std::to_string(decade) + " " + previous + " " + next + " decade");
        previous = next;
    }
    return referenceNetlist("heavy_load_ladder.cir", analysis, extension);
}

inline bool pollUntil(SimClient& client, std::chrono::milliseconds limit,
                      const std::function<bool(const Samples&)>& done)
{
    const auto deadline = Clock::now() + limit;
    while (Clock::now() < deadline) {
        if (done(client.poll())) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return false;
}

inline bool awaitState(SimClient& client, ipc::RunState state)
{
    return pollUntil(client, patience, [&](const Samples&) { return client.state() == state; });
}

inline bool awaitSamples(SimClient& client)
{
    return pollUntil(client, patience, [](const Samples& samples) { return !samples.empty(); });
}

inline Samples collectUntilFinished(SimClient& client, std::chrono::milliseconds limit)
{
    Samples collected;
    const auto append = [&](const Samples& samples) {
        collected.insert(collected.end(), samples.begin(), samples.end());
    };
    pollUntil(client, limit, [&](const Samples& samples) {
        append(samples);
        return client.state() != ipc::RunState::Running;
    });
    append(client.poll());
    return collected;
}

inline Samples samplesOf(const SimClient& client, const Samples& samples, const std::string& channelName)
{
    Samples selected;
    const auto channel = std::ranges::find(client.channels(), channelName, &ipc::Channel::name);
    if (channel != client.channels().end()) {
        std::ranges::copy_if(samples, std::back_inserter(selected),
                             [&](const ipc::StreamSample& sample) { return sample.channelId == channel->id; });
    }
    return selected;
}

inline long residentKilobytes(pid_t process)
{
    std::ifstream status("/proc/" + std::to_string(process) + "/status");
    for (std::string field; status >> field;) {
        if (field == "VmRSS:") {
            long kilobytes = 0;
            status >> kilobytes;
            return kilobytes;
        }
    }
    return 0;
}

inline double fundamentalAmplitude(const Samples& samples, double frequencyHertz, double fromSeconds)
{
    const double angular = 2.0 * std::numbers::pi * frequencyHertz;
    double sine = 0.0;
    double cosine = 0.0;
    double duration = 0.0;
    for (std::size_t index = 1; index < samples.size(); ++index) {
        const auto& left = samples[index - 1];
        const auto& right = samples[index];
        if (left.simTimeSeconds < fromSeconds) {
            continue;
        }
        const double step = right.simTimeSeconds - left.simTimeSeconds;
        sine += step / 2.0 * (left.value * std::sin(angular * left.simTimeSeconds)
                              + right.value * std::sin(angular * right.simTimeSeconds));
        cosine += step / 2.0 * (left.value * std::cos(angular * left.simTimeSeconds)
                                + right.value * std::cos(angular * right.simTimeSeconds));
        duration += step;
    }
    return duration > 0.0 ? 2.0 / duration * std::hypot(sine, cosine) : 0.0;
}

}
