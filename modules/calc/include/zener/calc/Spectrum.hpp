#pragma once

#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <vector>

namespace zener::calc {

inline constexpr std::size_t fewestSpectrumSamples = 16;
inline constexpr std::size_t mostSpectrumPoints = 262144;

struct Peak {
    double frequency{};
    double amplitude{};
};

struct Spectrum {
    std::size_t points{};
    double resolution{};
    std::vector<double> amplitudes{};
    std::optional<Peak> highestPeak{};
};

std::optional<Spectrum> spectrumOf(std::span<const double> values, double sampleRate, std::size_t points,
                                   double highestPeakFrequency = std::numeric_limits<double>::infinity());

}
