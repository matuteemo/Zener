#include <zener/calc/AntiAliasFilter.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <numeric>

namespace zener::calc {

namespace {

using contracts::Sample;

constexpr double pi = std::numbers::pi;
constexpr double fewestCellsPerSample = 8.0;
constexpr double roundingMargin = 1e-9;
constexpr double attenuation = 80.0;
constexpr double transitionWidth = 0.2;
constexpr double mostUnevenSteps = 2.0;
constexpr std::size_t pointsOfACurve = 4;

std::int64_t cellsPerSampleOf(double sampleRate, double longestStep)
{
    const double pointsPerSample = std::ceil(1.0 / (longestStep * sampleRate) - roundingMargin);
    return static_cast<std::int64_t>(std::max(fewestCellsPerSample, pointsPerSample));
}

double kaiserWeight(double position)
{
    constexpr double shape = 0.1102 * (attenuation - 8.7);
    return std::cyl_bessel_i(0.0, shape * std::sqrt(std::max(0.0, 1.0 - position * position)));
}

std::vector<double> coefficientsFor(std::int64_t cellsPerSample)
{
    const double cells = static_cast<double>(cellsPerSample);
    const double order = (attenuation - 7.95) / (2.285 * 2.0 * pi * transitionWidth / cells);
    const auto half = static_cast<std::int64_t>(std::ceil(order / 2.0));
    std::vector<double> coefficients;
    for (std::int64_t index = -half; index <= half; ++index) {
        const double angle = pi * static_cast<double>(index) / cells;
        const double response = index == 0 ? 1.0 : std::sin(angle) / angle;
        coefficients.push_back(response * kaiserWeight(static_cast<double>(index) / static_cast<double>(half)));
    }
    const double sum = std::accumulate(coefficients.begin(), coefficients.end(), 0.0);
    std::ranges::for_each(coefficients, [sum](double& coefficient) { coefficient /= sum; });
    return coefficients;
}

struct Chord {
    double duration;
    double slope;
};

Chord chordBetween(const Sample& first, const Sample& second)
{
    const double duration = second.time - first.time;
    return {.duration = duration, .slope = (second.value - first.value) / duration};
}

double slopeBetween(const Chord& before, const Chord& after)
{
    return (before.slope * after.duration + after.slope * before.duration) / (before.duration + after.duration);
}

}

struct AntiAliasFilter::Curve {
    double start;
    double end;
    double value;
    double slope;
    double quadratic;
    double cubic;

    static Curve through(std::span<const Sample, pointsOfACurve> points)
    {
        const auto before = chordBetween(points[0], points[1]);
        const auto chord = chordBetween(points[1], points[2]);
        const auto after = chordBetween(points[2], points[3]);
        const auto [shortest, longest] = std::minmax({before.duration, chord.duration, after.duration});
        const bool isEven = longest <= mostUnevenSteps * shortest;
        const double first = isEven ? slopeBetween(before, chord) : chord.slope;
        const double last = isEven ? slopeBetween(chord, after) : chord.slope;
        return {.start = points[1].time,
                .end = points[2].time,
                .value = points[1].value,
                .slope = first,
                .quadratic = (3.0 * chord.slope - 2.0 * first - last) / chord.duration,
                .cubic = (first + last - 2.0 * chord.slope) / (chord.duration * chord.duration)};
    }

    double areaUntil(double time) const
    {
        const double elapsed = time - start;
        return elapsed * (value + elapsed * (slope / 2.0 + elapsed * (quadratic / 3.0 + elapsed * cubic / 4.0)));
    }
};

AntiAliasFilter::AntiAliasFilter(double sampleRate, double longestStep)
    : rate{sampleRate},
      cellsPerSample{cellsPerSampleOf(sampleRate, longestStep)},
      cellWidth{1.0 / (static_cast<double>(cellsPerSample) * sampleRate)},
      coefficients{coefficientsFor(cellsPerSample)}
{
}

std::vector<Sample> AntiAliasFilter::filter(std::span<const Sample> samples)
{
    std::vector<Sample> output;
    for (const auto& sample : samples) {
        if (!recent.empty() && sample.time <= recent.back().time) {
            continue;
        }
        recent.push_back(sample);
        if (recent.size() == pointsOfACurve) {
            addMeans(Curve::through(std::span{recent}.first<pointsOfACurve>()), output);
            recent.erase(recent.begin());
        }
    }
    discardUsedMeans();
    return output;
}

void AntiAliasFilter::addMeans(const Curve& curve, std::vector<Sample>& output)
{
    if (!currentCell) {
        currentCell = static_cast<std::int64_t>(std::ceil(curve.start / cellWidth + 0.5));
    }
    double from = std::max(curve.start, (static_cast<double>(*currentCell) - 0.5) * cellWidth);
    double areaBefore = curve.areaUntil(from);
    while (from < curve.end) {
        const double cellEnd = (static_cast<double>(*currentCell) + 0.5) * cellWidth;
        const double until = std::min(cellEnd, curve.end);
        const double areaAfter = curve.areaUntil(until);
        area += areaAfter - areaBefore;
        areaBefore = areaAfter;
        from = until;
        if (cellEnd <= curve.end) {
            finishCell(output);
        }
    }
}

void AntiAliasFilter::finishCell(std::vector<Sample>& output)
{
    means.push_back(area / cellWidth);
    area = 0.0;
    const auto center = *currentCell - static_cast<std::int64_t>(coefficients.size() / 2);
    ++*currentCell;
    if (means.size() < coefficients.size() || center % cellsPerSample != 0) {
        return;
    }
    const auto used = std::span{means}.last(coefficients.size());
    output.push_back({.time = static_cast<double>(center / cellsPerSample) / rate,
                      .value = std::inner_product(used.begin(), used.end(), coefficients.begin(), 0.0)});
}

void AntiAliasFilter::discardUsedMeans()
{
    if (means.size() > coefficients.size()) {
        means.erase(means.begin(), means.end() - static_cast<std::ptrdiff_t>(coefficients.size()));
    }
}

}
