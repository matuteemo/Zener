#include <zener/calc/Spectrum.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <complex>
#include <numbers>
#include <utility>

namespace zener::calc {

namespace {

using Complex = std::complex<double>;

constexpr double pi = std::numbers::pi;
constexpr double negligibleRatio = 1e-6;

Complex multiply(Complex left, Complex right)
{
    return {left.real() * right.real() - left.imag() * right.imag(),
            left.real() * right.imag() + left.imag() * right.real()};
}

void reorder(std::vector<Complex>& values)
{
    for (std::size_t index = 1, reversed = 0; index < values.size(); ++index) {
        std::size_t bit = values.size() / 2;
        for (; (reversed & bit) != 0; bit /= 2) {
            reversed ^= bit;
        }
        reversed ^= bit;
        if (index < reversed) {
            std::swap(values[index], values[reversed]);
        }
    }
}

void transform(std::vector<Complex>& values, const std::vector<Complex>& rotations)
{
    const std::size_t count = values.size();
    reorder(values);
    for (std::size_t length = 2; length <= count; length *= 2) {
        const std::size_t half = length / 2;
        const std::size_t stride = count / length;
        for (std::size_t start = 0; start < count; start += length) {
            for (std::size_t offset = 0; offset < half; ++offset) {
                const auto even = values[start + offset];
                const auto odd = multiply(rotations[offset * stride], values[start + offset + half]);
                values[start + offset] = even + odd;
                values[start + offset + half] = even - odd;
            }
        }
    }
}

struct Tables {
    std::vector<double> weights{};
    std::vector<Complex> rotations{};
};

Tables tablesOf(std::size_t count)
{
    Tables tables{.weights = std::vector<double>(count), .rotations = std::vector<Complex>(count / 2)};
    const double step = 2.0 * pi / static_cast<double>(count);
    for (std::size_t index = 0; index < count; ++index) {
        tables.weights[index] = 1.0 - std::cos(step * static_cast<double>(index));
    }
    for (std::size_t index = 0; index < tables.rotations.size(); ++index) {
        tables.rotations[index] = std::polar(1.0, -step * static_cast<double>(index));
    }
    return tables;
}

const Tables& reusedTables(std::size_t count)
{
    thread_local Tables tables;
    if (tables.weights.size() != count) {
        tables = tablesOf(count);
    }
    return tables;
}

double weightedMean(std::span<const double> values, const std::vector<double>& weights)
{
    double sum = 0.0;
    for (std::size_t index = 0; index < values.size(); ++index) {
        sum += values[index] * weights[index];
    }
    return sum / static_cast<double>(values.size());
}

std::vector<double> amplitudesOf(std::span<const double> values)
{
    const std::size_t count = values.size();
    const auto& [weights, rotations] = reusedTables(count);
    const double mean = weightedMean(values, weights);
    std::vector<Complex> lines(count);
    for (std::size_t index = 0; index < count; ++index) {
        lines[index] = (values[index] - mean) * weights[index];
    }
    transform(lines, rotations);
    std::vector<double> amplitudes(count / 2 + 1);
    std::ranges::transform(std::span{lines}.first(amplitudes.size()), amplitudes.begin(),
                           [count](const Complex& line) { return 2.0 * std::abs(line) / static_cast<double>(count); });
    amplitudes.front() = std::abs(mean);
    amplitudes.back() /= 2.0;
    return amplitudes;
}

Peak interpolate(const std::vector<double>& amplitudes, std::size_t line, double resolution)
{
    const double below = line > 1 ? amplitudes[line - 1] : 0.0;
    const double above = line + 1 < amplitudes.size() ? amplitudes[line + 1] : 0.0;
    const double ratio = std::max(below, above) / amplitudes[line];
    const double offset = std::max(0.0, (2.0 * ratio - 1.0) / (ratio + 1.0));
    const double loss = offset > 0.0 ? std::sin(pi * offset) / (pi * offset * (1.0 - offset * offset)) : 1.0;
    const double position = static_cast<double>(line) + (above >= below ? offset : -offset);
    return {.frequency = position * resolution, .amplitude = amplitudes[line] / loss};
}

std::optional<Peak> findPeak(const std::vector<double>& amplitudes, double resolution, double highestFrequency,
                             double largestValue)
{
    const double lastLine = std::min(static_cast<double>(amplitudes.size() - 1), highestFrequency / resolution);
    if (lastLine < 1.0) {
        return std::nullopt;
    }
    const auto lines = std::span{amplitudes}.subspan(1, static_cast<std::size_t>(lastLine));
    const auto highest = std::ranges::max_element(lines);
    if (*highest <= negligibleRatio * largestValue) {
        return std::nullopt;
    }
    return interpolate(amplitudes, static_cast<std::size_t>(highest - lines.begin()) + 1, resolution);
}

double largestMagnitude(std::span<const double> values)
{
    const auto [lowest, highest] = std::ranges::minmax(values);
    return std::max(std::abs(lowest), std::abs(highest));
}

}

std::optional<Spectrum> spectrumOf(std::span<const double> values, double sampleRate, std::size_t points,
                                   double highestPeakFrequency)
{
    if (std::min(values.size(), points) < fewestSpectrumSamples) {
        return std::nullopt;
    }
    const auto used = std::bit_floor(std::min({values.size(), points, mostSpectrumPoints}));
    const auto latest = values.last(used);
    const double resolution = sampleRate / static_cast<double>(used);
    auto amplitudes = amplitudesOf(latest);
    const auto peak = findPeak(amplitudes, resolution, highestPeakFrequency, largestMagnitude(latest));
    return Spectrum{
        .points = used, .resolution = resolution, .amplitudes = std::move(amplitudes), .highestPeak = peak};
}

}
