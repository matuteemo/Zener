#pragma once

#include "LiveRun.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

namespace zener::sim::test {

inline constexpr double rampSeconds = 10e-6;
inline constexpr double jumpVolts = 5.0;
inline constexpr double timeConstantSeconds = 100e-6;
inline constexpr double jumpWindowSeconds = 5e-3;
inline constexpr double settledWindowSeconds = 1e-3;

inline std::vector<std::string> switchedRcNetlist(const std::string& maximumStep)
{
    return {"Switched RC", "VIN in 0 dc 0 external", "R1 in out 1k", "C1 out 0 100n",
            ".tran " + maximumStep + " 100 0 " + maximumStep, ".end"};
}

inline Samples collectFor(SimClient& client, double simulatedSeconds)
{
    Samples collected;
    pollUntil(client, patience, [&](const Samples& samples) {
        collected.insert(collected.end(), samples.begin(), samples.end());
        return !collected.empty()
            && collected.back().simTimeSeconds - collected.front().simTimeSeconds >= simulatedSeconds;
    });
    return collected;
}

inline Samples collectUntilInput(SimClient& client, double value)
{
    Samples collected;
    pollUntil(client, patience, [&](const Samples& samples) {
        collected.insert(collected.end(), samples.begin(), samples.end());
        const Samples input = samplesOf(client, samples, "in");
        return !input.empty() && input.back().value == value;
    });
    return collected;
}

inline Samples collectChange(SimClient& client, const Samples& before, double value)
{
    client.setInput("vin", value);
    const Samples change = collectUntilInput(client, value);
    const Samples after = collectFor(client, jumpWindowSeconds);
    Samples samples;
    std::ranges::copy_if(before, std::back_inserter(samples), [&](const auto& sample) {
        return sample.simTimeSeconds > before.back().simTimeSeconds - settledWindowSeconds;
    });
    samples.insert(samples.end(), change.begin(), change.end());
    samples.insert(samples.end(), after.begin(), after.end());
    return samples;
}

inline double chargedFraction(double elapsedSeconds)
{
    const double ramped = std::clamp(elapsedSeconds, 0.0, rampSeconds);
    const double lag = timeConstantSeconds * (1.0 - std::exp(-ramped / timeConstantSeconds));
    const double atRampEnd = (ramped - lag) / rampSeconds;
    if (elapsedSeconds <= rampSeconds) {
        return atRampEnd;
    }
    return 1.0 - (1.0 - atRampEnd) * std::exp(-(elapsedSeconds - rampSeconds) / timeConstantSeconds);
}

inline double jumpError(const SimClient& client, const Samples& samples, double from, double to)
{
    const Samples input = samplesOf(client, samples, "in");
    const auto moved = std::ranges::find_if(input, [from](const auto& sample) { return sample.value != from; });
    if (moved == input.begin() || moved == input.end()) {
        return std::numeric_limits<double>::infinity();
    }
    const double start = std::prev(moved)->simTimeSeconds;
    double worst = 0.0;
    for (const auto& sample : samplesOf(client, samples, "out")) {
        const double expected = from + (to - from) * chargedFraction(sample.simTimeSeconds - start);
        worst = std::max(worst, std::abs(sample.value - expected) / jumpVolts);
    }
    return worst;
}

inline double worstJumpError(SimClient& client, int cycles)
{
    Samples samples = collectFor(client, jumpWindowSeconds);
    double worst = 0.0;
    for (int cycle = 0; cycle < cycles; ++cycle) {
        samples = collectChange(client, samples, jumpVolts);
        worst = std::max(worst, jumpError(client, samples, 0.0, jumpVolts));
        samples = collectChange(client, samples, 0.0);
        worst = std::max(worst, jumpError(client, samples, jumpVolts, 0.0));
    }
    return worst;
}

}
