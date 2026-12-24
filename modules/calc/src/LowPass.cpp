#include <zener/calc/LowPass.hpp>

#include <cmath>
#include <numbers>

namespace zener::calc {

LowPass::LowPass(double cutoffHertz) : timeConstant{1.0 / (2.0 * std::numbers::pi * cutoffHertz)} {}

contracts::Sample LowPass::filter(contracts::Sample sample)
{
    if (!previousInput) {
        output = sample.value;
    } else if (const double elapsed = sample.time - previousInput->time; elapsed > 0.0) {
        const double delay = (sample.value - previousInput->value) / elapsed * timeConstant;
        const double settling = output - previousInput->value + delay;
        output = sample.value - delay + settling * std::exp(-elapsed / timeConstant);
    }
    previousInput = sample;
    return {.time = sample.time, .value = output};
}

}
