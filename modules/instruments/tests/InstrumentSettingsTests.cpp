#include <zener/instruments/Settings.hpp>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <functional>
#include <limits>
#include <ostream>
#include <string>

namespace {

using ::testing::HasSubstr;
using zener::contracts::ChannelSource;
using zener::contracts::MultimeterSettings;
using zener::contracts::OscilloscopeSettings;
using zener::instruments::defaultMultimeter;
using zener::instruments::defaultOscilloscope;
using zener::instruments::InvalidSettings;
using zener::instruments::validate;

template <typename Settings>
std::string rejectionOf(const Settings& settings)
{
    try {
        validate(settings);
    } catch (const InvalidSettings& error) {
        return error.what();
    }
    return "accepted";
}

TEST(InstrumentSettingsTests, OscilloscopeHasItsAgreedDefaults)
{
    const auto settings = defaultOscilloscope();

    EXPECT_DOUBLE_EQ(settings.channel_1.volts_per_division, 1.0);
    EXPECT_DOUBLE_EQ(settings.channel_2.volts_per_division, 1.0);
    EXPECT_FALSE(settings.channel_1.bandwidth.has_value());
    EXPECT_FALSE(settings.channel_1.source.has_value());
    EXPECT_DOUBLE_EQ(settings.seconds_per_division, 1e-3);
    EXPECT_EQ(settings.vertical_divisions, 8);
    EXPECT_DOUBLE_EQ(settings.sample_rate, 50e3);
}

TEST(InstrumentSettingsTests, TriggerAndSpectrumHaveTheirAgreedDefaults)
{
    const auto settings = defaultOscilloscope();

    EXPECT_EQ(settings.trigger.channel, 1);
    EXPECT_EQ(settings.trigger.slope, "rising");
    EXPECT_EQ(settings.trigger.mode, "automatic");
    EXPECT_DOUBLE_EQ(settings.trigger.level, 0.0);
    EXPECT_FALSE(settings.spectrum.enabled);
    EXPECT_EQ(settings.spectrum.points, 65536);
}

TEST(InstrumentSettingsTests, AntiAliasIsOffWithAFactorOfFourByDefault)
{
    const auto settings = defaultOscilloscope();

    EXPECT_FALSE(settings.spectrum.anti_alias);
    EXPECT_EQ(settings.spectrum.oversampling, 4);
}

TEST(InstrumentSettingsTests, MultimeterMeasuresVoltageByDefault)
{
    const auto settings = defaultMultimeter();

    EXPECT_EQ(settings.function, "voltage");
    EXPECT_DOUBLE_EQ(settings.sample_rate, 50e3);
    EXPECT_FALSE(settings.bandwidth.has_value());
}

struct OscilloscopeChange {
    std::string setting;
    std::string name;
    std::function<void(OscilloscopeSettings&)> apply;
};

void PrintTo(const OscilloscopeChange& change, std::ostream* output)
{
    *output << change.name;
}

std::string nameOf(const ::testing::TestParamInfo<OscilloscopeChange>& tested)
{
    return tested.param.name;
}

class InvalidOscilloscopeSettingsTests : public ::testing::TestWithParam<OscilloscopeChange> {};

TEST_P(InvalidOscilloscopeSettingsTests, SettingOutOfRangeIsRejectedAndNamed)
{
    auto settings = defaultOscilloscope();
    GetParam().apply(settings);

    const auto message = rejectionOf(settings);

    EXPECT_THAT(message, HasSubstr(GetParam().setting));
}

INSTANTIATE_TEST_SUITE_P(
    EveryLimit, InvalidOscilloscopeSettingsTests,
    ::testing::Values(
        OscilloscopeChange{"volts_per_division", "NoVolts", [](auto& s) { s.channel_1.volts_per_division = 0.0; }},
        OscilloscopeChange{"volts_per_division", "SecondChannel", [](auto& s) { s.channel_2.volts_per_division = -1.0; }},
        OscilloscopeChange{"seconds_per_division", "NoTime", [](auto& s) { s.seconds_per_division = 0.0; }},
        OscilloscopeChange{"seconds_per_division", "LongTime", [](auto& s) { s.seconds_per_division = 0.6; }},
        OscilloscopeChange{"vertical_divisions", "ThreeDivisions", [](auto& s) { s.vertical_divisions = 3; }},
        OscilloscopeChange{"vertical_divisions", "SeventeenDivisions", [](auto& s) { s.vertical_divisions = 17; }},
        OscilloscopeChange{"sample_rate", "SlowRate", [](auto& s) { s.sample_rate = 999.0; }},
        OscilloscopeChange{"sample_rate", "FastRate", [](auto& s) { s.sample_rate = 2e6; }},
        OscilloscopeChange{"bandwidth", "NoBandwidth", [](auto& s) { s.channel_2.bandwidth = 0.0; }},
        OscilloscopeChange{"points", "NotAPowerOfTwo", [](auto& s) { s.spectrum.points = 5000; }},
        OscilloscopeChange{"points", "FewPoints", [](auto& s) { s.spectrum.points = 2048; }},
        OscilloscopeChange{"points", "ManyPoints", [](auto& s) { s.spectrum.points = 524288; }},
        OscilloscopeChange{"delay", "EndlessDelay",
                           [](auto& s) { s.delay = std::numeric_limits<double>::infinity(); }}),
    nameOf);

INSTANTIATE_TEST_SUITE_P(
    EveryFactor, InvalidOscilloscopeSettingsTests,
    ::testing::Values(
        OscilloscopeChange{"oversampling", "NegativeFactor", [](auto& s) { s.spectrum.oversampling = -4; }},
        OscilloscopeChange{"oversampling", "NoFactor", [](auto& s) { s.spectrum.oversampling = 0; }},
        OscilloscopeChange{"oversampling", "FactorOfThree", [](auto& s) { s.spectrum.oversampling = 3; }},
        OscilloscopeChange{"oversampling", "FactorOfSixteen", [](auto& s) { s.spectrum.oversampling = 16; }}),
    nameOf);

class ValidOscilloscopeSettingsTests : public ::testing::TestWithParam<OscilloscopeChange> {};

TEST_P(ValidOscilloscopeSettingsTests, LimitIsAccepted)
{
    auto settings = defaultOscilloscope();
    GetParam().apply(settings);

    EXPECT_EQ(rejectionOf(settings), "accepted");
}

INSTANTIATE_TEST_SUITE_P(
    EveryLimit, ValidOscilloscopeSettingsTests,
    ::testing::Values(OscilloscopeChange{"", "Defaults", [](auto&) {}},
                      OscilloscopeChange{"", "LongTime", [](auto& s) { s.seconds_per_division = 0.5; }},
                      OscilloscopeChange{"", "FourDivisions", [](auto& s) { s.vertical_divisions = 4; }},
                      OscilloscopeChange{"", "SixteenDivisions", [](auto& s) { s.vertical_divisions = 16; }},
                      OscilloscopeChange{"", "SlowRate", [](auto& s) { s.sample_rate = 1e3; }},
                      OscilloscopeChange{"", "FastRate", [](auto& s) { s.sample_rate = 1e6; }},
                      OscilloscopeChange{"", "FewPoints", [](auto& s) { s.spectrum.points = 4096; }},
                      OscilloscopeChange{"", "ManyPoints", [](auto& s) { s.spectrum.points = 262144; }}),
    nameOf);

INSTANTIATE_TEST_SUITE_P(
    EveryFactor, ValidOscilloscopeSettingsTests,
    ::testing::Values(OscilloscopeChange{"", "FactorOfOne", [](auto& s) { s.spectrum.oversampling = 1; }},
                      OscilloscopeChange{"", "FactorOfTwo", [](auto& s) { s.spectrum.oversampling = 2; }},
                      OscilloscopeChange{"", "FactorOfFour", [](auto& s) { s.spectrum.oversampling = 4; }},
                      OscilloscopeChange{"", "FactorOfEight", [](auto& s) { s.spectrum.oversampling = 8; }}),
    nameOf);

TEST(InstrumentSettingsTests, MultimeterRejectsItsOwnLimits)
{
    auto slow = defaultMultimeter();
    slow.sample_rate = 10.0;
    auto narrow = defaultMultimeter();
    narrow.bandwidth = -1.0;

    EXPECT_THAT(rejectionOf(slow), HasSubstr("sample_rate"));
    EXPECT_THAT(rejectionOf(narrow), HasSubstr("bandwidth"));
}

struct SourceCase {
    std::string name;
    std::string function;
    ChannelSource source;
    bool isAccepted;
};

void PrintTo(const SourceCase& tested, std::ostream* output)
{
    *output << tested.name;
}

class MultimeterSourceSettingsTests : public ::testing::TestWithParam<SourceCase> {};

TEST_P(MultimeterSourceSettingsTests, SourceMustFitTheFunction)
{
    MultimeterSettings settings{.function = GetParam().function, .sample_rate = 50e3, .source = GetParam().source};

    const auto message = rejectionOf(settings);

    EXPECT_EQ(message == "accepted", GetParam().isAccepted) << message;
    EXPECT_THAT(message, HasSubstr(GetParam().isAccepted ? "accepted" : "source"));
}

const ChannelSource net{.component_id = "R1", .pin = "1"};
const ChannelSource current{.component_id = "R1"};

INSTANTIATE_TEST_SUITE_P(EveryFunction, MultimeterSourceSettingsTests,
                         ::testing::Values(SourceCase{"VoltageOfANet", "voltage", net, true},
                                           SourceCase{"VoltageOfACurrent", "voltage", current, false},
                                           SourceCase{"CurrentOfAComponent", "current", current, true},
                                           SourceCase{"CurrentOfANet", "current", net, false},
                                           SourceCase{"ResistanceOfANet", "resistance", net, false},
                                           SourceCase{"ResistanceOfACurrent", "resistance", current, false}),
                         [](const auto& tested) { return tested.param.name; });

}
