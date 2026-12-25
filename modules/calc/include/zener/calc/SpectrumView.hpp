#pragma once

#include <zener/calc/Spectrum.hpp>

#include <optional>
#include <vector>

namespace zener::calc {

enum class Sides { One, Two };
enum class Magnitude { Amplitude, Power };

struct Line {
    double frequency{};
    double value{};
};

struct SpectrumView {
    double firstFrequency{};
    double resolution{};
    std::vector<double> lines{};
    std::optional<Line> highestPeak{};
};

SpectrumView viewOf(const Spectrum& spectrum, Sides sides, Magnitude magnitude);

double decibelsOf(double value, Magnitude magnitude);

}
