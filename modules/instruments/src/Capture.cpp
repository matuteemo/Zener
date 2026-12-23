#include <zener/instruments/Capture.hpp>

#include <algorithm>
#include <iterator>

namespace zener::instruments {

namespace {

constexpr std::size_t slack = captureCapacity / 8;
constexpr std::size_t largestMemory = captureCapacity + slack;

}

double effectiveRate(double requestedRate, double longestStep)
{
    return std::min(requestedRate, 1.0 / longestStep);
}

Capture::Capture(double sampleRate, std::optional<double> bandwidth) : resampler{sampleRate}
{
    memory.reserve(2 * largestMemory);
    if (bandwidth) {
        filter.emplace(*bandwidth);
    }
}

void Capture::add(std::span<const contracts::Sample> samples)
{
    std::vector<contracts::Sample> filtered;
    if (filter) {
        filtered.reserve(samples.size());
        std::ranges::transform(samples, std::back_inserter(filtered),
                               [this](const auto& sample) { return filter->filter(sample); });
        samples = filtered;
    }
    std::ranges::for_each(resampler.resample(samples), [this](const auto& sample) { store(sample); });
}

void Capture::store(contracts::Sample sample)
{
    if (memory.size() < largestMemory) {
        memory.push_back(sample);
        keptEnd = memory.size();
    } else {
        const std::size_t repeated = position + largestMemory;
        memory[position] = sample;
        if (repeated < memory.size()) {
            memory[repeated] = sample;
        } else {
            memory.push_back(sample);
        }
        keptEnd = repeated + 1;
        position = (position + 1) % largestMemory;
    }
    keptCount = std::min(keptCount + 1, largestMemory);
}

bool Capture::isOverfull() const
{
    return keptCount > captureCapacity + slack / 2;
}

void Capture::trim()
{
    keptCount = std::min(keptCount, captureCapacity);
}

std::span<const contracts::Sample> Capture::latest() const
{
    return kept().last(std::min(keptCount, captureCapacity));
}

std::span<const contracts::Sample> Capture::kept() const
{
    return std::span{memory}.subspan(keptEnd - keptCount, keptCount);
}

std::span<const contracts::Sample> Capture::between(double start, double end) const
{
    const auto samples = kept();
    const auto first = std::ranges::lower_bound(samples, start, {}, &contracts::Sample::time);
    const auto last = std::ranges::upper_bound(first, samples.end(), end, {}, &contracts::Sample::time);
    return {first, last};
}

}
