#include <zener/instruments/FilteredCapture.hpp>

#include <vector>

namespace zener::instruments {

FilteredCapture::FilteredCapture(double sampleRate, double longestStep, std::optional<double> bandwidth)
    : antiAlias{sampleRate, longestStep}, capture{sampleRate, std::nullopt}
{
    if (bandwidth) {
        channelFilter.emplace(*bandwidth);
    }
}

void FilteredCapture::add(std::span<const contracts::Sample> samples)
{
    if (!channelFilter) {
        capture.add(antiAlias.filter(samples));
        return;
    }
    std::vector<contracts::Sample> limited;
    limited.reserve(samples.size());
    for (const auto& sample : samples) {
        limited.push_back(channelFilter->filter(sample));
    }
    capture.add(antiAlias.filter(limited));
}

std::span<const contracts::Sample> FilteredCapture::latest() const
{
    return capture.latest();
}

}
