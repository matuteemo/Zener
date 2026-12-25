#include <zener/instruments/SpectrumLimits.hpp>

#include <zener/instruments/Capture.hpp>

#include <algorithm>

namespace zener::instruments {

namespace {

constexpr double validPart = 0.4;

}

double neededStep(const contracts::OscilloscopeSettings& settings)
{
    const double factor = settings.spectrum.anti_alias ? static_cast<double>(settings.spectrum.oversampling) : 1.0;
    return std::min(longestStandardStep, 1.0 / (factor * settings.sample_rate));
}

SpectrumLimits limitsOf(const contracts::OscilloscopeSettings& settings, double step)
{
    const double rate = effectiveRate(settings.sample_rate, step);
    const double factor = 1.0 / (step * rate);
    SpectrumLimits limits{.step = step, .oversampling = factor, .halfRate = rate / 2.0};
    if (settings.spectrum.anti_alias) {
        limits.validUpTo = validPart * rate;
        limits.protectedUpTo = (factor - validPart) * rate;
    }
    return limits;
}

}
