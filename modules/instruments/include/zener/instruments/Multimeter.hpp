#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/contracts/ISimulator.hpp>
#include <zener/instruments/Capture.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <span>

namespace zener::instruments {

enum class MeterInput : std::uint8_t { Voltage, Current, TestCurrent };

enum class ReadingState : std::uint8_t { NoSignal, Valid, OverRange, Powered };

struct MultimeterReading {
    ReadingState state{ReadingState::NoSignal};
    std::optional<double> direct{};
    std::optional<double> alternating{};
    std::optional<double> total{};
    std::optional<double> resistance{};
    double sampleRate{};
};

class Multimeter {
public:
    Multimeter(contracts::MultimeterSettings settings, double inputResistance);

    void startRun(double longestStep);
    void configure(contracts::MultimeterSettings settings);
    void add(MeterInput input, std::span<const contracts::Sample> samples);

    const contracts::MultimeterSettings& settings() const;
    MultimeterReading reading() const;

private:
    void restart();
    MultimeterReading signalReading(std::span<const contracts::Sample> samples) const;
    MultimeterReading resistanceReading() const;

    contracts::MultimeterSettings current;
    double inputResistance;
    double step{longestStandardStep};
    std::map<MeterInput, Capture> captures{};
};

}
