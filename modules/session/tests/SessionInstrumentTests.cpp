#include "InstrumentFixture.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <functional>
#include <ostream>
#include <string>
#include <vector>

namespace zener::session::samples {

namespace {

using ::testing::Contains;
using ::testing::HasSubstr;
using ::testing::IsSupersetOf;
using ::testing::Not;
using contracts::ChannelSource;
using contracts::ConfigureMultimeter;
using contracts::ConfigureOscilloscope;
using contracts::FullSignal;
using contracts::MultimeterSettings;
using contracts::OscilloscopeSettings;
using contracts::StartSimulation;
using contracts::StopSimulation;

using SessionInstrumentTests = InstrumentSessionTests;

TEST_F(SessionInstrumentTests, NewInstrumentsHaveTheDefaultSettings)
{
    EXPECT_EQ(session->oscilloscopeSettings(uuid(oscilloscope)), instruments::defaultOscilloscope());
    EXPECT_EQ(session->multimeterSettings(uuid(multimeter)), instruments::defaultMultimeter());
}

TEST_F(SessionInstrumentTests, ConfigurationIsKeptInTheCircuitAndPublishesOneEvent)
{
    std::vector<Event> events;
    const auto subscription = record(events);

    const auto result = configure([](auto& settings) { settings.channel_1.volts_per_division = 5.0; });

    EXPECT_TRUE(result.ok()) << result.message;
    EXPECT_EQ(events, (std::vector<Event>{Event::InstrumentChanged}));
    const auto settings = session->oscilloscopeSettings(upperCaseUuid(oscilloscope));
    ASSERT_TRUE(settings.has_value());
    EXPECT_DOUBLE_EQ(settings->channel_1.volts_per_division, 5.0);
    EXPECT_EQ(session->circuit().components.at(5).oscilloscope, settings);
}

TEST_F(SessionInstrumentTests, SameSettingsPublishNothing)
{
    std::vector<Event> events;
    const auto subscription = record(events);

    EXPECT_TRUE(configure([](auto&) {}).ok());
    EXPECT_TRUE(configureMeter([](auto&) {}).ok());

    EXPECT_TRUE(events.empty());
}

TEST_F(SessionInstrumentTests, SettingsChangeDuringARunWithoutRestartingIt)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));

    const auto result = configure([](auto& settings) { settings.channel_1.volts_per_division = 2.0; });

    EXPECT_TRUE(result.ok()) << result.message;
    EXPECT_EQ(session->oscilloscopeSettings(uuid(oscilloscope))->channel_1.volts_per_division, 2.0);
    EXPECT_EQ(simulator.netlists.size(), 1U);
    EXPECT_EQ(session->simulation().state, SimulationState::Running);
}

struct RejectedSetting {
    std::string name;
    std::function<void(OscilloscopeSettings&)> change;
    std::string culprit;
};

void PrintTo(const RejectedSetting& rejected, std::ostream* output)
{
    *output << rejected.name;
}

class RejectedSettingSessionTests : public InstrumentSessionTests,
                                    public ::testing::WithParamInterface<RejectedSetting> {};

TEST_P(RejectedSettingSessionTests, InvalidSettingIsNamedAndChangesNothing)
{
    std::vector<Event> events;
    const auto subscription = record(events);

    const auto result = configure(GetParam().change);

    EXPECT_EQ(result.code, "invalid_setting");
    EXPECT_THAT(result.message, HasSubstr(GetParam().culprit));
    EXPECT_EQ(session->oscilloscopeSettings(uuid(oscilloscope)), instruments::defaultOscilloscope());
    EXPECT_TRUE(events.empty());
}

ChannelSource sourceOf(int component, std::optional<std::string> pin = std::nullopt)
{
    return {.component_id = uuid(component), .pin = std::move(pin)};
}

INSTANTIATE_TEST_SUITE_P(
    EveryKind, RejectedSettingSessionTests,
    ::testing::Values(
        RejectedSetting{"NoVolts", [](auto& s) { s.channel_1.volts_per_division = 0.0; }, "volts_per_division"},
        RejectedSetting{"FastRate", [](auto& s) { s.sample_rate = 2e6; }, "sample_rate"},
        RejectedSetting{"OddPoints", [](auto& s) { s.spectrum.points = 5000; }, "points"},
        RejectedSetting{"UnknownComponent", [](auto& s) { s.channel_1.source = sourceOf(absent, "1"); }, "source"},
        RejectedSetting{"UnknownPin", [](auto& s) { s.channel_1.source = sourceOf(resistor, "3"); }, "source"},
        RejectedSetting{"NoMeasuredCurrent", [](auto& s) { s.channel_2.source = sourceOf(ground); }, "source"}),
    [](const auto& tested) { return tested.param.name; });

TEST_F(SessionInstrumentTests, SourceThatDoesNotFitTheFunctionIsRejected)
{
    const auto result = configureMeter([](auto& settings) { settings.source = sourceOf(resistor); });

    EXPECT_EQ(result.code, "invalid_setting");
    EXPECT_THAT(result.message, HasSubstr("source"));
}

TEST_F(SessionInstrumentTests, AnotherComponentIsNotAnInstrument)
{
    const auto scope = session->execute(
        ConfigureOscilloscope{.component_id = uuid(resistor), .settings = instruments::defaultOscilloscope()});
    const auto meter = session->execute(
        ConfigureMultimeter{.component_id = uuid(oscilloscope), .settings = instruments::defaultMultimeter()});
    const auto unknown = session->execute(
        ConfigureMultimeter{.component_id = uuid(absent), .settings = instruments::defaultMultimeter()});

    EXPECT_EQ(scope.code, "not_an_oscilloscope");
    EXPECT_EQ(meter.code, "not_a_multimeter");
    EXPECT_EQ(unknown.code, "unknown_component");
}

TEST_F(SessionInstrumentTests, QueriesOfAnotherComponentAreEmpty)
{
    EXPECT_FALSE(session->oscilloscopeSettings(uuid(resistor)).has_value());
    EXPECT_FALSE(session->oscilloscopeView(uuid(multimeter), 100).has_value());
    EXPECT_FALSE(session->oscilloscopeSpectra(uuid(absent)).has_value());
    EXPECT_FALSE(session->multimeterSettings(uuid(oscilloscope)).has_value());
    EXPECT_FALSE(session->multimeterReading(uuid(resistor)).has_value());
    EXPECT_TRUE(session->oscilloscopeView(uuid(oscilloscope), 100).has_value());
    EXPECT_TRUE(session->multimeterReading(uuid(multimeter)).has_value());
}

TEST_F(SessionInstrumentTests, RunMeasuresTheWiredPinsOfEveryInstrument)
{
    ASSERT_TRUE(accepts(StartSimulation{}));

    EXPECT_THAT(simulator.fullSignals,
                IsSupersetOf({firstChannel, secondChannel, meterVoltage, shuntCurrent, testCurrent}));
}

TEST_F(SessionInstrumentTests, ChosenSourcesReplaceTheWiredPins)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));

    const auto result = configure([](auto& settings) {
        settings.channel_1.source = sourceOf(source, "positive");
        settings.channel_2.source = sourceOf(resistor);
    });

    EXPECT_TRUE(result.ok()) << result.message;
    EXPECT_THAT(simulator.fullSignals, Contains(FullSignal{.name = "3", .isCurrent = false}));
    EXPECT_THAT(simulator.fullSignals, Contains(FullSignal{.name = "VR1_sense", .isCurrent = true}));
    EXPECT_THAT(simulator.fullSignals, Not(Contains(firstChannel)));
    EXPECT_EQ(simulator.netlists.size(), 1U);
}

TEST_F(SessionInstrumentTests, SourceOnTheGroundReadsZero)
{
    ASSERT_TRUE(configure([](auto& settings) { settings.channel_1.source = sourceOf(source, "negative"); }).ok());
    ASSERT_TRUE(accepts(StartSimulation{}));
    deliver(secondChannel, sineSteps(1.0, 1000.0, 0.1));

    const auto view = session->oscilloscopeView(uuid(oscilloscope), 100);

    ASSERT_TRUE(view && view->channels[0].metrics);
    EXPECT_DOUBLE_EQ(view->channels[0].metrics->maximum, 0.0);
    EXPECT_DOUBLE_EQ(view->channels[0].metrics->minimum, 0.0);
}

TEST_F(SessionInstrumentTests, DeliveredSamplesReachTheView)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));

    deliver(firstChannel, sineSteps(1.0, 1000.0, 0.1));

    const auto view = session->oscilloscopeView(uuid(oscilloscope), 100);
    ASSERT_TRUE(view && view->channels[0].metrics && view->channels[0].metrics->frequency);
    EXPECT_NEAR(view->channels[0].metrics->rms, 0.7071, 0.0071);
    EXPECT_NEAR(*view->channels[0].metrics->frequency, 1000.0, 1.0);
    EXPECT_FALSE(view->isIncomplete);
}

TEST_F(SessionInstrumentTests, LostSamplesMakeTheViewIncomplete)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    simulator.stream.isIncomplete = true;

    deliver(firstChannel, sineSteps(1.0, 1000.0, 0.005));

    const auto view = session->oscilloscopeView(uuid(oscilloscope), 100);
    ASSERT_TRUE(view.has_value());
    EXPECT_TRUE(view->isIncomplete);
}

TEST_F(SessionInstrumentTests, StoppedSimulationHasNoReadings)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    deliver(firstChannel, sineSteps(1.0, 1000.0, 0.1));
    deliver(meterVoltage, sineSteps(1.0, 1000.0, 0.3));
    ASSERT_EQ(session->multimeterReading(uuid(multimeter))->state, instruments::ReadingState::Valid);

    ASSERT_TRUE(accepts(StopSimulation{}));

    EXPECT_FALSE(session->oscilloscopeView(uuid(oscilloscope), 100)->channels[0].metrics.has_value());
    EXPECT_EQ(session->multimeterReading(uuid(multimeter))->state, instruments::ReadingState::NoSignal);
}

TEST_F(SessionInstrumentTests, SimulationThatFailsInACommandHasNoReadings)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    deliver(firstChannel, sineSteps(1.0, 1000.0, 0.1));
    deliver(meterVoltage, sineSteps(1.0, 1000.0, 0.3));
    ASSERT_EQ(session->multimeterReading(uuid(multimeter))->state, instruments::ReadingState::Valid);
    simulator.outcomeOfNextCall = SimulationState::Failed;

    session->execute(contracts::PauseSimulation{});

    ASSERT_EQ(session->simulation().state, SimulationState::Failed);
    EXPECT_FALSE(session->oscilloscopeView(uuid(oscilloscope), 100)->channels[0].metrics.has_value());
    EXPECT_EQ(session->multimeterReading(uuid(multimeter))->state, instruments::ReadingState::NoSignal);
}

TEST_F(SessionInstrumentTests, PausedSimulationKeepsTheCapture)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    deliver(firstChannel, sineSteps(1.0, 1000.0, 0.5));
    ASSERT_TRUE(accepts(contracts::PauseSimulation{}));

    ASSERT_TRUE(configure([](auto& settings) { settings.seconds_per_division = 1e-2; }).ok());

    const auto view = session->oscilloscopeView(uuid(oscilloscope), 100);
    ASSERT_TRUE(view && view->channels[0].metrics);
    EXPECT_NEAR(view->end - view->start, 0.1, 1e-6);
}

TEST_F(SessionInstrumentTests, ResistanceFunctionSwitchesTheTestSourceDuringARun)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    ASSERT_TRUE(simulator.inputs.contains("VXMM1_control"));
    const double before = simulator.inputs.at("VXMM1_control");

    ASSERT_TRUE(configureMeter([](auto& settings) { settings.function = "resistance"; }).ok());
    const double during = simulator.inputs.at("VXMM1_control");
    ASSERT_TRUE(configureMeter([](auto&) {}).ok());

    EXPECT_DOUBLE_EQ(before, 0.0);
    EXPECT_DOUBLE_EQ(during, 1.0);
    EXPECT_DOUBLE_EQ(simulator.inputs.at("VXMM1_control"), 0.0);
    EXPECT_EQ(simulator.netlists.size(), 1U);
}

TEST_F(SessionInstrumentTests, ResistanceFunctionChosenBeforeTheRunIsApplied)
{
    ASSERT_TRUE(configureMeter([](auto& settings) { settings.function = "resistance"; }).ok());

    ASSERT_TRUE(accepts(StartSimulation{}));

    ASSERT_TRUE(simulator.inputs.contains("VXMM1_control"));
    EXPECT_DOUBLE_EQ(simulator.inputs.at("VXMM1_control"), 1.0);
}

TEST_F(SessionInstrumentTests, FastestInstrumentSetsTheStepOfTheRun)
{
    ASSERT_TRUE(configure([](auto& settings) { settings.sample_rate = 200e3; }).ok());
    ASSERT_TRUE(configureMeter([](auto& settings) { settings.sample_rate = 10e3; }).ok());

    ASSERT_TRUE(accepts(StartSimulation{}));

    EXPECT_THAT(simulator.netlists.back(), Contains(".tran 5e-06 1e6 0 5e-06"));
}

TEST_F(SessionInstrumentTests, AntiAliasFilterShortensTheStepOfTheRun)
{
    ASSERT_TRUE(configure([](auto& settings) { settings.spectrum.anti_alias = true; }).ok());

    ASSERT_TRUE(accepts(StartSimulation{}));

    EXPECT_THAT(simulator.netlists.back(), Contains(".tran 5e-06 1e6 0 5e-06"));
}

TEST_F(SessionInstrumentTests, SlowInstrumentsKeepTheUsualStep)
{
    ASSERT_TRUE(configure([](auto& settings) { settings.sample_rate = 1e3; }).ok());
    ASSERT_TRUE(configureMeter([](auto& settings) { settings.sample_rate = 1e3; }).ok());

    ASSERT_TRUE(accepts(StartSimulation{}));

    EXPECT_THAT(simulator.netlists.back(), Contains(".tran 20u 1e6 0 20u"));
}

}

}
