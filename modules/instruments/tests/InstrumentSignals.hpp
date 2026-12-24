#pragma once

#include <zener/contracts/ISimulator.hpp>
#include <zener/instruments/Settings.hpp>

#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <vector>

namespace zener::instruments::samples {

using Signal = std::function<double(double)>;
using Trace = std::vector<contracts::Sample>;

inline constexpr double standardStep = 20e-6;

inline Signal sine(double amplitude, double frequency, double offset = 0.0)
{
    return [=](double time) { return offset + amplitude * std::sin(2.0 * std::numbers::pi * frequency * time); };
}

inline Signal constant(double value)
{
    return [=](double) { return value; };
}

inline Trace steps(const Signal& signal, double from, double to, double step = standardStep)
{
    Trace trace;
    const auto first = std::llround(from / step);
    const auto last = std::llround(to / step);
    for (auto index = first; index < last; ++index) {
        const double time = static_cast<double>(index) * step;
        trace.push_back({.time = time, .value = signal(time)});
    }
    return trace;
}

}
