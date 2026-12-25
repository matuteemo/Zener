#include <zener/instruments/Settings.hpp>

#include <bit>
#include <cmath>
#include <cstdint>
#include <string>

namespace zener::instruments {

namespace {

constexpr double longestDivision = 0.5;
constexpr std::int64_t fewestDivisions = 4;
constexpr std::int64_t mostDivisions = 16;
constexpr double lowestRate = 1e3;
constexpr double highestRate = 1e6;
constexpr double standardRate = 50e3;
constexpr std::int64_t fewestPoints = 4096;
constexpr std::int64_t mostPoints = 262144;
constexpr std::int64_t standardPoints = 65536;
constexpr std::int64_t highestOversampling = 8;
constexpr std::int64_t standardOversampling = 4;

void require(bool isValid, const std::string& setting, const std::string& rule)
{
    if (!isValid) {
        throw InvalidSettings("'" + setting + "' " + rule);
    }
}

bool isAboveZero(double value)
{
    return std::isfinite(value) && value > 0.0;
}

void validateRate(double rate)
{
    require(rate >= lowestRate && rate <= highestRate, "sample_rate", "must be from 1000 to 1000000 samples per second");
}

void validateBandwidth(const std::optional<double>& bandwidth)
{
    require(!bandwidth || isAboveZero(*bandwidth), "bandwidth", "must be above zero");
}

void validate(const contracts::OscilloscopeChannel& channel)
{
    require(isAboveZero(channel.volts_per_division), "volts_per_division", "must be above zero");
    require(std::isfinite(channel.position), "position", "must be finite");
    validateBandwidth(channel.bandwidth);
}

bool isPowerOfTwo(std::int64_t value)
{
    return value > 0 && std::has_single_bit(static_cast<std::uint64_t>(value));
}

void validate(const contracts::SpectrumSettings& spectrum)
{
    require(spectrum.points >= fewestPoints && spectrum.points <= mostPoints && isPowerOfTwo(spectrum.points),
            "points", "must be a power of two from 4096 to 262144");
    require(spectrum.oversampling <= highestOversampling && isPowerOfTwo(spectrum.oversampling), "oversampling",
            "must be 1, 2, 4 or 8");
}

void validateSource(const contracts::MultimeterSettings& settings)
{
    if (!settings.source) {
        return;
    }
    require(settings.function != "resistance", "source", "cannot be chosen to measure a resistance");
    require(settings.function != "voltage" || settings.source->pin, "source", "must be a pin to measure a voltage");
    require(settings.function != "current" || !settings.source->pin, "source",
            "must be a component without a pin to measure a current");
}

}

contracts::OscilloscopeSettings defaultOscilloscope()
{
    const contracts::OscilloscopeChannel channel{.volts_per_division = 1.0, .position = 0.0};
    return {.channel_1 = channel,
            .channel_2 = channel,
            .trigger = {.channel = 1, .slope = "rising", .level = 0.0, .mode = "automatic"},
            .spectrum = {.enabled = false,
                         .points = standardPoints,
                         .anti_alias = false,
                         .oversampling = standardOversampling},
            .seconds_per_division = 1e-3,
            .delay = 0.0,
            .vertical_divisions = 8,
            .sample_rate = standardRate};
}

contracts::MultimeterSettings defaultMultimeter()
{
    return {.function = "voltage", .sample_rate = standardRate};
}

void validate(const contracts::OscilloscopeSettings& settings)
{
    validate(settings.channel_1);
    validate(settings.channel_2);
    require(std::isfinite(settings.trigger.level), "level", "must be finite");
    validate(settings.spectrum);
    require(isAboveZero(settings.seconds_per_division) && settings.seconds_per_division <= longestDivision,
            "seconds_per_division", "must be above zero and up to 0.5 s");
    require(std::isfinite(settings.delay), "delay", "must be finite");
    require(settings.vertical_divisions >= fewestDivisions && settings.vertical_divisions <= mostDivisions,
            "vertical_divisions", "must be from 4 to 16");
    validateRate(settings.sample_rate);
}

void validate(const contracts::MultimeterSettings& settings)
{
    validateRate(settings.sample_rate);
    validateBandwidth(settings.bandwidth);
    validateSource(settings);
}

}
