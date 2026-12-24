#include <zener/calc/Resampler.hpp>

#include <cmath>

namespace zener::calc {

Resampler::Resampler(double sampleRate) : rate{sampleRate} {}

std::vector<contracts::Sample> Resampler::resample(std::span<const contracts::Sample> samples)
{
    std::vector<contracts::Sample> uniform;
    for (const auto& sample : samples) {
        if (!previous) {
            previous = sample;
            nextIndex = static_cast<std::int64_t>(std::ceil(sample.time * rate));
        }
        const double elapsed = sample.time - previous->time;
        for (double time = static_cast<double>(nextIndex) / rate; time <= sample.time;
             time = static_cast<double>(++nextIndex) / rate) {
            const double progress = elapsed > 0.0 ? (time - previous->time) / elapsed : 1.0;
            uniform.push_back({.time = time, .value = std::lerp(previous->value, sample.value, progress)});
        }
        previous = sample;
    }
    return uniform;
}

}
