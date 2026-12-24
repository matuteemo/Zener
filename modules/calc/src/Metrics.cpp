#include <zener/calc/Metrics.hpp>

#include <algorithm>
#include <cmath>
#include <numeric>

namespace zener::calc {

namespace {

using contracts::Sample;
using Samples = std::span<const Sample>;

constexpr double constantRatio = 1e-6;
constexpr double smallestVariation = 1e-12;
constexpr double hysteresis = 0.1;

struct Range {
    double lowest;
    double highest;
};

Range rangeOf(Samples samples)
{
    const auto [lowest, highest] = std::ranges::minmax_element(samples, {}, &Sample::value);
    return {lowest->value, highest->value};
}

bool isConstant(const Range& range)
{
    const double scale = std::max(std::abs(range.lowest), std::abs(range.highest));
    return range.highest - range.lowest <= std::max(constantRatio * scale, smallestVariation);
}

double crossingTime(const Sample& before, const Sample& after, double level)
{
    return before.time + (after.time - before.time) * (level - before.value) / (after.value - before.value);
}

double valueAt(const Sample& before, const Sample& after, double time)
{
    return std::lerp(before.value, after.value, (time - before.time) / (after.time - before.time));
}

template <typename Visit>
void visitSegments(Samples samples, double start, double end, Visit visit)
{
    for (std::size_t index = 1; index < samples.size(); ++index) {
        const auto& before = samples[index - 1];
        const auto& after = samples[index];
        const double from = std::max(before.time, start);
        const double to = std::min(after.time, end);
        if (to > from) {
            visit(to - from, from > before.time ? valueAt(before, after, from) : before.value,
                  to < after.time ? valueAt(before, after, to) : after.value);
        }
    }
}

Metrics measureBetween(Samples samples, double start, double end)
{
    double lowest = INFINITY;
    double highest = -INFINITY;
    double integral = 0.0;
    visitSegments(samples, start, end, [&](double duration, double first, double last) {
        lowest = std::min({lowest, first, last});
        highest = std::max({highest, first, last});
        integral += duration * (first + last) / 2.0;
    });
    const double mean = integral / (end - start);
    double squares = 0.0;
    visitSegments(samples, start, end, [&](double duration, double first, double last) {
        const double before = first - mean;
        const double after = last - mean;
        squares += duration * (before * before + before * after + after * after) / 3.0;
    });
    const double variance = squares / (end - start);
    return {.rms = std::sqrt(mean * mean + variance),
            .alternatingRms = std::sqrt(variance),
            .mean = mean,
            .minimum = lowest,
            .maximum = highest,
            .peakToPeak = highest - lowest};
}

}

std::optional<Metrics> measure(Samples samples)
{
    if (samples.empty()) {
        return std::nullopt;
    }
    if (samples.back().time > samples.front().time) {
        return measureBetween(samples, samples.front().time, samples.back().time);
    }
    const double value = samples.back().value;
    return Metrics{.rms = std::abs(value), .mean = value, .minimum = value, .maximum = value};
}

std::optional<Metrics> measureWholeCycles(Samples samples)
{
    const auto cycles = findCycles(samples);
    if (!cycles) {
        return measure(samples);
    }
    auto metrics = measureBetween(samples, cycles->start, cycles->end);
    metrics.period = (cycles->end - cycles->start) / static_cast<double>(cycles->count);
    metrics.frequency = 1.0 / *metrics.period;
    return metrics;
}

bool isConstant(Samples samples)
{
    return samples.empty() || isConstant(rangeOf(samples));
}

std::optional<Cycles> findCycles(Samples samples)
{
    if (samples.empty()) {
        return std::nullopt;
    }
    const auto range = rangeOf(samples);
    if (isConstant(range)) {
        return std::nullopt;
    }
    const auto [lowest, highest] = range;
    const double middle = std::midpoint(lowest, highest);
    const double armingLevel = middle - hysteresis * (highest - lowest);
    std::optional<Cycles> cycles;
    bool isArmed = false;
    for (std::size_t index = 0; index < samples.size(); ++index) {
        const auto& sample = samples[index];
        if (sample.value <= armingLevel) {
            isArmed = true;
        } else if (isArmed && sample.value >= middle) {
            isArmed = false;
            const double crossing = crossingTime(samples[index - 1], sample, middle);
            if (cycles) {
                cycles->end = crossing;
                ++cycles->count;
            } else {
                cycles = Cycles{.start = crossing, .end = crossing};
            }
        }
    }
    return cycles && cycles->count > 0 ? cycles : std::nullopt;
}

}
