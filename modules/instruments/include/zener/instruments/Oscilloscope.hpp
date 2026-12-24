#pragma once

#include <zener/calc/Metrics.hpp>
#include <zener/calc/Spectrum.hpp>
#include <zener/contracts/Formats.hpp>
#include <zener/contracts/ISimulator.hpp>
#include <zener/instruments/Capture.hpp>

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace zener::instruments {

inline constexpr std::size_t oscilloscopeChannels = 2;

struct Column {
    double lowest{};
    double highest{};
};

struct ChannelView {
    std::vector<std::optional<Column>> columns{};
    std::optional<calc::Metrics> metrics{};
};

struct OscilloscopeView {
    std::array<ChannelView, oscilloscopeChannels> channels{};
    double start{};
    double end{};
    std::optional<double> triggerTime{};
    bool isIncomplete{};
    double sampleRate{};
};

struct SpectrumInput {
    std::vector<double> values{};
    double sampleRate{};
    std::size_t points{};
};

struct Loss {
    double from{};
    double to{};
};

class Oscilloscope {
public:
    explicit Oscilloscope(contracts::OscilloscopeSettings settings);

    void startRun(double longestStep);
    void configure(contracts::OscilloscopeSettings settings);
    void add(std::size_t channel, std::span<const contracts::Sample> samples);
    void markLoss();

    double effectiveSampleRate() const;
    const contracts::OscilloscopeSettings& settings() const;
    std::vector<contracts::Sample> capture(std::size_t channel) const;
    OscilloscopeView view(std::size_t columns) const;
    std::optional<SpectrumInput> spectrumInput(std::size_t channel) const;

private:
    struct Channel {
        Capture capture;
        std::vector<Loss> losses{};
        bool isLosing{false};
    };

    struct HeldWindow {
        double trigger{};
        double start{};
        double end{};
        std::array<std::vector<contracts::Sample>, oscilloscopeChannels> samples{};
        bool isIncomplete{};
    };

    struct Window {
        double start{};
        double end{};
        std::optional<double> trigger{};
    };

    Capture emptyCapture(std::size_t channel) const;
    double duration() const;
    Window windowAround(double trigger) const;
    Window latestWindow() const;
    std::optional<double> latestTime() const;
    std::optional<double> latestTrigger() const;
    bool isCut(const Window& window) const;
    bool isIncomplete(const Window& window) const;
    bool capturesHeldWindow() const;
    void holdLatestTrigger();
    void hold(double trigger);

    contracts::OscilloscopeSettings current;
    double step{longestStandardStep};
    std::array<Channel, oscilloscopeChannels> channels;
    std::optional<HeldWindow> held{};
};

}
