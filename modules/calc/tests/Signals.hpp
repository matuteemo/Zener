#pragma once

#include <zener/contracts/ISimulator.hpp>

#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <vector>

namespace zener::calc::samples {

using Signal = std::function<double(double)>;
using Trace = std::vector<contracts::Sample>;

inline Signal sine(double amplitude, double frequency, double offset = 0.0)
{
    return [=](double time) { return offset + amplitude * std::sin(2.0 * std::numbers::pi * frequency * time); };
}

inline Signal square(double low, double high, double frequency)
{
    return [=](double time) { return std::fmod(time * frequency, 1.0) < 0.5 ? high : low; };
}

inline Trace trace(const Signal& signal, double sampleRate, double seconds, double start = 0.0)
{
    Trace samples;
    const auto count = static_cast<std::size_t>(std::llround(seconds * sampleRate));
    for (std::size_t index = 0; index <= count; ++index) {
        const double time = start + static_cast<double>(index) / sampleRate;
        samples.push_back({.time = time, .value = signal(time)});
    }
    return samples;
}

inline Trace unevenTrace(const Signal& signal, double seconds)
{
    Trace samples;
    double time = 0.0;
    for (std::size_t index = 0; time <= seconds; ++index) {
        samples.push_back({.time = time, .value = signal(time)});
        time += index % 3 == 0 ? 3e-6 : 20e-6;
    }
    return samples;
}

inline std::vector<double> values(const Signal& signal, double sampleRate, std::size_t count)
{
    std::vector<double> result;
    for (std::size_t index = 0; index < count; ++index) {
        result.push_back(signal((static_cast<double>(index) + 0.5) / sampleRate));
    }
    return result;
}

}
