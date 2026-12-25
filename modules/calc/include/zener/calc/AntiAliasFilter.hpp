#pragma once

#include <zener/contracts/ISimulator.hpp>

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace zener::calc {

class AntiAliasFilter {
public:
    AntiAliasFilter(double sampleRate, double longestStep);

    std::vector<contracts::Sample> filter(std::span<const contracts::Sample> samples);

private:
    struct Curve;

    void addMeans(const Curve& curve, std::vector<contracts::Sample>& output);
    void finishCell(std::vector<contracts::Sample>& output);
    void discardUsedMeans();

    double rate;
    std::int64_t cellsPerSample;
    double cellWidth;
    std::vector<double> coefficients;
    std::vector<contracts::Sample> recent{};
    std::vector<double> means{};
    std::optional<std::int64_t> currentCell{};
    double area{0.0};
};

}
