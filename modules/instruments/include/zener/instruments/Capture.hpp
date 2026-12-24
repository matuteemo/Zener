#pragma once

#include <zener/calc/LowPass.hpp>
#include <zener/calc/Resampler.hpp>
#include <zener/contracts/ISimulator.hpp>

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace zener::instruments {

inline constexpr std::size_t captureCapacity = 262144;
inline constexpr double longestStandardStep = 20e-6;

double effectiveRate(double requestedRate, double longestStep);

class Capture {
public:
    Capture(double sampleRate, std::optional<double> bandwidth);

    void add(std::span<const contracts::Sample> samples);
    bool isOverfull() const;
    void trim();

    std::span<const contracts::Sample> latest() const;
    std::span<const contracts::Sample> kept() const;
    std::span<const contracts::Sample> between(double start, double end) const;

private:
    std::optional<calc::LowPass> filter;
    calc::Resampler resampler;
    void store(contracts::Sample sample);

    std::vector<contracts::Sample> memory{};
    std::size_t position{0};
    std::size_t keptEnd{0};
    std::size_t keptCount{0};
};

}
