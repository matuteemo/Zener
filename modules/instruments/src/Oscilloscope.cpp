#include <zener/instruments/Oscilloscope.hpp>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

namespace zener::instruments {

namespace {

using contracts::OscilloscopeSettings;
using contracts::Sample;
using Samples = std::span<const Sample>;

constexpr double horizontalDivisions = 10.0;
constexpr std::size_t samplesInAPart = 4096;

const contracts::OscilloscopeChannel& channelOf(const OscilloscopeSettings& settings, std::size_t channel)
{
    return channel == 0 ? settings.channel_1 : settings.channel_2;
}

bool crosses(const Sample& before, const Sample& after, const contracts::Trigger& trigger)
{
    return trigger.slope == "rising" ? before.value < trigger.level && after.value >= trigger.level
                                     : before.value > trigger.level && after.value <= trigger.level;
}

double crossingTime(const Sample& before, const Sample& after, double level)
{
    return before.time + (after.time - before.time) * (level - before.value) / (after.value - before.value);
}

std::vector<std::optional<Column>> reduce(Samples samples, double start, double end, std::size_t count)
{
    std::vector<std::optional<Column>> columns(count);
    if (count == 0) {
        return columns;
    }
    const double columnsPerSecond = static_cast<double>(count) / (end - start);
    for (const auto& sample : samples) {
        const auto position = static_cast<std::size_t>(std::max(0.0, (sample.time - start) * columnsPerSecond));
        auto& column = columns[std::min(position, count - 1)];
        column = column ? Column{std::min(column->lowest, sample.value), std::max(column->highest, sample.value)}
                        : Column{sample.value, sample.value};
    }
    return columns;
}

Samples between(const std::vector<Sample>& samples, double start, double end)
{
    const auto first = std::ranges::lower_bound(samples, start, {}, &Sample::time);
    const auto last = std::ranges::upper_bound(first, samples.end(), end, {}, &Sample::time);
    return {first, last};
}

}

Oscilloscope::Oscilloscope(OscilloscopeSettings settings)
    : current{std::move(settings)}, channels{emptyChannel(0), emptyChannel(1)}
{
}

Oscilloscope::Channel Oscilloscope::emptyChannel(std::size_t channel) const
{
    return {.capture = {effectiveSampleRate(), channelOf(current, channel).bandwidth},
            .filtered = emptyFilteredCapture(channel)};
}

std::optional<FilteredCapture> Oscilloscope::emptyFilteredCapture(std::size_t channel) const
{
    if (!current.spectrum.anti_alias) {
        return std::nullopt;
    }
    return FilteredCapture{effectiveSampleRate(), step, channelOf(current, channel).bandwidth};
}

void Oscilloscope::startRun(double longestStep)
{
    step = longestStep;
    held.reset();
    for (std::size_t channel = 0; channel < channels.size(); ++channel) {
        channels[channel] = emptyChannel(channel);
    }
}

void Oscilloscope::configure(OscilloscopeSettings settings)
{
    holdLatestTrigger();
    const auto previous = std::exchange(current, std::move(settings));
    const bool changesRate = effectiveRate(previous.sample_rate, step) != effectiveSampleRate();
    if (previous.trigger != current.trigger) {
        held.reset();
    }
    for (std::size_t channel = 0; channel < channels.size(); ++channel) {
        const auto& before = channelOf(previous, channel);
        const auto& now = channelOf(current, channel);
        if (changesRate || before.bandwidth != now.bandwidth || before.source != now.source) {
            channels[channel] = emptyChannel(channel);
            held.reset();
        } else if (previous.spectrum.anti_alias != current.spectrum.anti_alias) {
            channels[channel].filtered = emptyFilteredCapture(channel);
        }
    }
    if (held) {
        hold(held->trigger);
    }
}

void Oscilloscope::add(std::size_t channel, Samples samples)
{
    if (samples.empty()) {
        return;
    }
    auto& used = channels.at(channel);
    if (!used.losses.empty() && !used.isLosing && std::isinf(used.losses.back().to)) {
        used.losses.back().to = samples.front().time;
    }
    used.isLosing = false;
    if (used.filtered) {
        used.filtered->add(samples);
    }
    for (std::size_t start = 0; start < samples.size(); start += samplesInAPart) {
        used.capture.add(samples.subspan(start, std::min(samplesInAPart, samples.size() - start)));
        if (used.capture.isOverfull()) {
            holdLatestTrigger();
            used.capture.trim();
        }
    }
    const auto kept = used.capture.kept();
    if (!kept.empty()) {
        std::erase_if(used.losses, [&](const Loss& loss) { return loss.to < kept.front().time; });
    }
}

void Oscilloscope::markLoss()
{
    for (auto& channel : channels) {
        channel.isLosing = true;
        if (channel.losses.empty() || std::isfinite(channel.losses.back().to)) {
            const auto kept = channel.capture.kept();
            channel.losses.push_back({.from = kept.empty() ? -INFINITY : kept.back().time, .to = INFINITY});
        }
    }
}

void Oscilloscope::restart(std::size_t channel)
{
    channels.at(channel) = emptyChannel(channel);
    if (!held) {
        return;
    }
    if (static_cast<std::size_t>(current.trigger.channel - 1) == channel) {
        held.reset();
    } else {
        held->samples[channel].clear();
    }
}

double Oscilloscope::effectiveSampleRate() const
{
    return effectiveRate(current.sample_rate, step);
}

const OscilloscopeSettings& Oscilloscope::settings() const
{
    return current;
}

std::vector<Sample> Oscilloscope::capture(std::size_t channel) const
{
    const auto samples = channels.at(channel).capture.latest();
    return {samples.begin(), samples.end()};
}

double Oscilloscope::duration() const
{
    return horizontalDivisions * current.seconds_per_division;
}

Oscilloscope::Window Oscilloscope::windowAround(double trigger) const
{
    const double center = trigger + current.delay;
    return {.start = center - duration() / 2.0, .end = center + duration() / 2.0, .trigger = trigger};
}

Oscilloscope::Window Oscilloscope::latestWindow() const
{
    const double end = latestTime().value_or(0.0) + std::min(0.0, current.delay);
    return {.start = end - duration(), .end = end};
}

std::optional<double> Oscilloscope::latestTime() const
{
    std::optional<double> latest;
    for (const auto& channel : channels) {
        if (const auto samples = channel.capture.kept(); !samples.empty()) {
            latest = std::min(latest.value_or(samples.back().time), samples.back().time);
        }
    }
    return latest;
}

std::optional<double> Oscilloscope::latestTrigger() const
{
    const auto end = latestTime();
    if (!end) {
        return std::nullopt;
    }
    const double latestStart = *end - current.delay - duration() / 2.0;
    const auto samples = channels.at(static_cast<std::size_t>(current.trigger.channel - 1)).capture.kept();
    for (std::size_t index = samples.size(); index > 1; --index) {
        const auto& before = samples[index - 2];
        const auto& after = samples[index - 1];
        if (before.time > latestStart || !crosses(before, after, current.trigger)) {
            continue;
        }
        const double crossing = crossingTime(before, after, current.trigger.level);
        if (crossing <= latestStart) {
            return crossing;
        }
    }
    return std::nullopt;
}

bool Oscilloscope::isCut(const Window& window) const
{
    return std::ranges::any_of(channels, [&](const Channel& channel) {
        const auto samples = channel.capture.kept();
        return samples.size() >= captureCapacity && window.start < samples.front().time;
    });
}

bool Oscilloscope::isIncomplete(const Window& window) const
{
    return std::ranges::any_of(channels, [&](const Channel& channel) {
        return !channel.capture.kept().empty() && std::ranges::any_of(channel.losses, [&](const Loss& loss) {
            return loss.from < window.end && loss.to > window.start;
        });
    });
}

void Oscilloscope::holdLatestTrigger()
{
    if (current.trigger.mode != "normal") {
        return;
    }
    const auto trigger = latestTrigger();
    if (trigger && (!held || held->trigger <= *trigger)) {
        hold(*trigger);
    }
}

bool Oscilloscope::capturesHeldWindow() const
{
    for (std::size_t channel = 0; channel < channels.size(); ++channel) {
        const auto& samples = held->samples[channel];
        const auto captured = channels[channel].capture.kept();
        if (!samples.empty() && (captured.empty() || captured.front().time > samples.front().time)) {
            return false;
        }
    }
    return true;
}

void Oscilloscope::hold(double trigger)
{
    const auto window = windowAround(trigger);
    if (held && held->trigger == trigger) {
        const bool isInside = held->start <= window.start && held->end >= window.end;
        if (isInside || !capturesHeldWindow()) {
            return;
        }
    }
    HeldWindow kept{.trigger = trigger,
                    .start = window.start,
                    .end = std::min(window.end, latestTime().value_or(window.start)),
                    .isIncomplete = isIncomplete(window)};
    for (std::size_t channel = 0; channel < channels.size(); ++channel) {
        const auto samples = channels[channel].capture.between(window.start, window.end);
        kept.samples[channel].assign(samples.begin(), samples.end());
    }
    held = std::move(kept);
}

OscilloscopeView Oscilloscope::view(std::size_t columns) const
{
    const auto trigger = latestTrigger();
    const auto live = trigger ? windowAround(*trigger) : latestWindow();
    const bool isNormal = current.trigger.mode == "normal";
    const bool usesHeld = isNormal && held && (!trigger || (isCut(live) && held->trigger >= *trigger));
    const auto window = usesHeld ? windowAround(held->trigger) : live;
    OscilloscopeView view{.start = window.start,
                          .end = window.end,
                          .triggerTime = window.trigger,
                          .isIncomplete = usesHeld ? held->isIncomplete : isIncomplete(window),
                          .sampleRate = effectiveSampleRate(),
                          .spectrumLimits = limitsOf(current, step)};
    const bool isWaiting = isNormal && !window.trigger;
    for (std::size_t channel = 0; channel < channels.size(); ++channel) {
        const auto kept = usesHeld ? between(held->samples[channel], window.start, window.end)
                                   : channels[channel].capture.between(window.start, window.end);
        const auto shown = isWaiting ? Samples{} : kept;
        view.channels[channel] = {.columns = reduce(shown, window.start, window.end, columns),
                                  .metrics = calc::measureWholeCycles(shown)};
    }
    return view;
}

std::optional<SpectrumInput> Oscilloscope::spectrumInput(std::size_t channel) const
{
    const auto& used = channels.at(channel);
    const auto samples = used.filtered ? used.filtered->latest() : used.capture.latest();
    if (!current.spectrum.enabled || samples.size() < calc::fewestSpectrumSamples) {
        return std::nullopt;
    }
    const auto points = static_cast<std::size_t>(current.spectrum.points);
    const auto observed = samples.last(std::min(samples.size(), points));
    SpectrumInput input{.sampleRate = effectiveSampleRate(), .points = points};
    input.highestPeakFrequency = limitsOf(current, step).validUpTo.value_or(input.highestPeakFrequency);
    input.values.reserve(observed.size());
    std::ranges::transform(observed, std::back_inserter(input.values), &Sample::value);
    return input;
}

}
