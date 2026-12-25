#pragma once

#include <zener/contracts/Formats.hpp>

#include <optional>

namespace zener::instruments {

struct SpectrumLimits {
    double step{};
    double oversampling{};
    double halfRate{};
    std::optional<double> validUpTo{};
    std::optional<double> protectedUpTo{};

    bool operator==(const SpectrumLimits&) const = default;
};

double neededStep(const contracts::OscilloscopeSettings& settings);
SpectrumLimits limitsOf(const contracts::OscilloscopeSettings& settings, double step);

}
