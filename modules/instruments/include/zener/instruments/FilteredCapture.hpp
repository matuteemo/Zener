#pragma once

#include <zener/calc/AntiAliasFilter.hpp>
#include <zener/calc/LowPass.hpp>
#include <zener/contracts/ISimulator.hpp>
#include <zener/instruments/Capture.hpp>

#include <optional>
#include <span>

namespace zener::instruments {

class FilteredCapture {
public:
    FilteredCapture(double sampleRate, double longestStep, std::optional<double> bandwidth);

    void add(std::span<const contracts::Sample> samples);
    std::span<const contracts::Sample> latest() const;

private:
    std::optional<calc::LowPass> channelFilter{};
    calc::AntiAliasFilter antiAlias;
    Capture capture;
};

}
