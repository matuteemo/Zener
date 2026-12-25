#include <zener/calc/SpectrumView.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace zener::calc {

namespace {

constexpr double lowestDecibels = -120.0;

double valueOf(double amplitude, Magnitude magnitude)
{
    return magnitude == Magnitude::Power ? amplitude * amplitude : amplitude;
}

double toneValueOf(double amplitude, Sides sides, Magnitude magnitude)
{
    const double side = sides == Sides::Two ? 0.5 : 1.0;
    const double squaredRms = magnitude == Magnitude::Power ? 0.5 : 1.0;
    return valueOf(amplitude, magnitude) * side * squaredRms;
}

std::vector<double> linesOfOneSide(const std::vector<double>& amplitudes, Sides sides, Magnitude magnitude)
{
    std::vector<double> lines(amplitudes.size());
    std::ranges::transform(amplitudes, lines.begin(), [=](double amplitude) {
        return toneValueOf(amplitude, sides, magnitude);
    });
    lines.front() = valueOf(amplitudes.front(), magnitude);
    lines.back() = valueOf(amplitudes.back(), magnitude);
    return lines;
}

std::vector<double> mirrored(const std::vector<double>& lines)
{
    std::vector<double> both(lines.rbegin(), lines.rend());
    both.insert(both.end(), lines.begin() + 1, lines.end() - 1);
    return both;
}

}

SpectrumView viewOf(const Spectrum& spectrum, Sides sides, Magnitude magnitude)
{
    if (spectrum.amplitudes.size() < 2) {
        return {};
    }
    SpectrumView view{.resolution = spectrum.resolution,
                      .lines = linesOfOneSide(spectrum.amplitudes, sides, magnitude)};
    if (sides == Sides::Two) {
        view.firstFrequency = -spectrum.resolution * static_cast<double>(spectrum.amplitudes.size() - 1);
        view.lines = mirrored(view.lines);
    }
    if (spectrum.highestPeak) {
        view.highestPeak = Line{.frequency = spectrum.highestPeak->frequency,
                                .value = toneValueOf(spectrum.highestPeak->amplitude, sides, magnitude)};
    }
    return view;
}

double decibelsOf(double value, Magnitude magnitude)
{
    if (!std::isfinite(value) || value <= 0.0) {
        return lowestDecibels;
    }
    const double factor = magnitude == Magnitude::Power ? 10.0 : 20.0;
    return std::max(lowestDecibels, factor * std::log10(value));
}

}
