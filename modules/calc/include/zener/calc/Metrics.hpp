#pragma once

#include <zener/contracts/ISimulator.hpp>

#include <cstddef>
#include <optional>
#include <span>

namespace zener::calc {

struct Metrics {
    double rms{};
    double alternatingRms{};
    double mean{};
    double minimum{};
    double maximum{};
    double peakToPeak{};
    std::optional<double> frequency{};
    std::optional<double> period{};
};

struct Cycles {
    double start{};
    double end{};
    std::size_t count{};
};

std::optional<Metrics> measure(std::span<const contracts::Sample> samples);
std::optional<Metrics> measureWholeCycles(std::span<const contracts::Sample> samples);
std::optional<Cycles> findCycles(std::span<const contracts::Sample> samples);
bool isConstant(std::span<const contracts::Sample> samples);

}
