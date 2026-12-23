#pragma once

#include <zener/contracts/ISimulator.hpp>

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace zener::calc {

class Resampler {
public:
    explicit Resampler(double sampleRate);

    std::vector<contracts::Sample> resample(std::span<const contracts::Sample> samples);

private:
    double rate;
    std::optional<contracts::Sample> previous{};
    std::int64_t nextIndex{0};
};

}
