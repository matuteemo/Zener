#include <zener/instruments/Multimeter.hpp>

#include <zener/calc/Metrics.hpp>

#include <algorithm>
#include <array>
#include <utility>

namespace zener::instruments {

namespace {

using contracts::Sample;
using Samples = std::span<const Sample>;

constexpr double shortestReading = 0.2;
constexpr std::array cycleSearches{0.25, 0.5, 1.0, 2.0, 4.0, 6.0};
constexpr double highestResistance = 100e6;
constexpr double testVoltage = 1.0;
constexpr double voltageTolerance = 1e-3;
constexpr double currentTolerance = 1e-9;

Samples latest(Samples samples, double seconds)
{
    const double start = samples.back().time - seconds;
    return {std::ranges::lower_bound(samples, start, {}, &Sample::time), samples.end()};
}

calc::Metrics measureLatest(Samples samples)
{
    const auto recent = latest(samples, shortestReading);
    if (calc::isConstant(recent)) {
        return *calc::measure(recent);
    }
    for (const double seconds : cycleSearches) {
        const auto searched = latest(samples, seconds);
        const auto cycles = calc::findCycles(searched);
        if (cycles && cycles->end - cycles->start >= shortestReading) {
            return *calc::measureWholeCycles(searched);
        }
        if (searched.size() == samples.size()) {
            break;
        }
    }
    return *calc::measure(recent);
}

}

Multimeter::Multimeter(contracts::MultimeterSettings settings, double resistanceOfInput)
    : current{std::move(settings)}, inputResistance{resistanceOfInput}
{
    restart();
}

void Multimeter::startRun(double longestStep)
{
    step = longestStep;
    restart();
}

void Multimeter::configure(contracts::MultimeterSettings settings)
{
    const bool keepsCapture =
        effectiveRate(settings.sample_rate, step) == effectiveRate(current.sample_rate, step) &&
        settings.function == current.function && settings.bandwidth == current.bandwidth &&
        settings.source == current.source;
    current = std::move(settings);
    if (!keepsCapture) {
        restart();
    }
}

void Multimeter::restart()
{
    const double rate = effectiveRate(current.sample_rate, step);
    captures.clear();
    if (current.function == "current") {
        captures.try_emplace(MeterInput::Current, rate, current.bandwidth);
        return;
    }
    captures.try_emplace(MeterInput::Voltage, rate, current.bandwidth);
    if (current.function == "resistance") {
        captures.try_emplace(MeterInput::TestCurrent, rate, current.bandwidth);
    }
}

void Multimeter::add(MeterInput input, Samples samples)
{
    const auto used = captures.find(input);
    if (used == captures.end()) {
        return;
    }
    used->second.add(samples);
    if (used->second.isOverfull()) {
        used->second.trim();
    }
}

const contracts::MultimeterSettings& Multimeter::settings() const
{
    return current;
}

MultimeterReading Multimeter::reading() const
{
    if (std::ranges::any_of(captures, [](const auto& used) { return used.second.latest().empty(); })) {
        return {.sampleRate = effectiveRate(current.sample_rate, step)};
    }
    return current.function == "resistance" ? resistanceReading()
                                            : signalReading(captures.begin()->second.latest());
}

MultimeterReading Multimeter::signalReading(Samples samples) const
{
    const auto metrics = measureLatest(samples);
    return {.state = ReadingState::Valid,
            .direct = metrics.mean,
            .alternating = metrics.alternatingRms,
            .total = metrics.rms,
            .sampleRate = effectiveRate(current.sample_rate, step)};
}

MultimeterReading Multimeter::resistanceReading() const
{
    const auto meanOf = [this](MeterInput input) {
        return calc::measure(latest(captures.at(input).latest(), shortestReading))->mean;
    };
    const double voltage = meanOf(MeterInput::Voltage);
    const double testCurrent = meanOf(MeterInput::TestCurrent);
    MultimeterReading reading{.sampleRate = effectiveRate(current.sample_rate, step)};
    if (voltage < -voltageTolerance || voltage > testVoltage + voltageTolerance || testCurrent < -currentTolerance) {
        reading.state = ReadingState::Powered;
        return reading;
    }
    const double measuredCurrent = testCurrent - voltage / inputResistance;
    if (measuredCurrent <= 0.0 || voltage > highestResistance * measuredCurrent) {
        reading.state = ReadingState::OverRange;
        return reading;
    }
    reading.state = ReadingState::Valid;
    reading.resistance = voltage / measuredCurrent;
    return reading;
}

}
