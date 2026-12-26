#include "InstrumentFixture.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

namespace zener::session::samples {

namespace {

using ::testing::Contains;
using ::testing::HasSubstr;
using ::testing::Not;
using contracts::AddWire;
using contracts::ChannelSource;
using contracts::Command;
using contracts::ComponentPin;
using contracts::DeleteElements;
using contracts::FullSignal;
using contracts::MoveElements;
using contracts::MoveProbe;
using contracts::MultimeterSettings;
using contracts::PlaceProbe;
using contracts::Point;
using contracts::SetProbeLabel;
using instruments::ReadingState;

constexpr int voltageProbe = 21;
constexpr int currentProbe = 22;
constexpr int secondCurrentProbe = 23;
constexpr int branch = 24;
constexpr int looseWire = 25;

const FullSignal ledAnode{.name = "1", .isCurrent = false};
const FullSignal supply{.name = "3", .isCurrent = false};
const FullSignal resistorCurrent{.name = "VR1_sense", .isCurrent = true};

constexpr Point onTheLed = at(8, -2);
constexpr Point onTheSupply = at(0, -2);

ComponentPin pinOf(int component, std::string pin)
{
    return {.component_id = uuid(component), .pin = std::move(pin)};
}

std::vector<contracts::Sample> constantSteps(double value)
{
    auto trace = sineSteps(0.0, 1.0, 0.3);
    for (auto& sample : trace) {
        sample.value = value;
    }
    return trace;
}

class SessionProbeTests : public InstrumentSessionTests {
protected:
    void SetUp() override
    {
        ASSERT_NO_FATAL_FAILURE(InstrumentSessionTests::SetUp());
        ASSERT_TRUE(accepts(AddWire{.id = uuid(branch), .points = {onTheLed, at(8, -6)}}));
        ASSERT_TRUE(accepts(PlaceProbe{.id = uuid(voltageProbe), .reference = "TP1", .position = onTheLed}));
        ASSERT_TRUE(accepts(PlaceProbe{.id = uuid(currentProbe), .reference = "TP2", .target = pinOf(resistor, "1")}));
    }

    void observe(int probe)
    {
        ASSERT_TRUE(configure([&](auto& settings) { settings.channel_1.probe_id = uuid(probe); }).ok());
        ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    }

    std::optional<calc::Metrics> metricsOf(std::size_t channel) const
    {
        const auto view = session->oscilloscopeView(uuid(oscilloscope), 100);
        return view ? view->channels.at(channel).metrics : std::nullopt;
    }
};

TEST_F(SessionProbeTests, VoltageProbeReplacesTheWiredPin)
{
    ASSERT_NO_FATAL_FAILURE(observe(voltageProbe));

    EXPECT_THAT(simulator.fullSignals, Contains(ledAnode));
    EXPECT_THAT(simulator.fullSignals, Not(Contains(firstChannel)));
}

TEST_F(SessionProbeTests, CurrentProbeIsPositiveWhenTheCurrentEntersItsPin)
{
    ASSERT_TRUE(accepts(
        PlaceProbe{.id = uuid(secondCurrentProbe), .reference = "TP3", .target = pinOf(resistor, "2")}));
    ASSERT_TRUE(configure([](auto& settings) {
                    settings.channel_1.probe_id = uuid(currentProbe);
                    settings.channel_2.probe_id = uuid(secondCurrentProbe);
                }).ok());
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));

    deliver(resistorCurrent, constantSteps(5e-3));

    ASSERT_TRUE(metricsOf(0) && metricsOf(1));
    EXPECT_DOUBLE_EQ(metricsOf(0)->maximum, 5e-3);
    EXPECT_DOUBLE_EQ(metricsOf(1)->minimum, -5e-3);
}

TEST_F(SessionProbeTests, VoltageProbeOnTheGroundReadsZero)
{
    ASSERT_TRUE(accepts(MoveProbe{.probe_id = uuid(voltageProbe), .position = at(0, 2)}));
    ASSERT_NO_FATAL_FAILURE(observe(voltageProbe));

    deliver(secondChannel, constantSteps(1.0));

    ASSERT_TRUE(metricsOf(0).has_value());
    EXPECT_DOUBLE_EQ(metricsOf(0)->maximum, 0.0);
}

TEST_F(SessionProbeTests, LooseProbeHasNoReading)
{
    ASSERT_TRUE(accepts(MoveProbe{.probe_id = uuid(voltageProbe), .position = at(90, 90)}));
    ASSERT_TRUE(configureMeter([](auto& settings) { settings.probe_id = uuid(voltageProbe); }).ok());
    ASSERT_NO_FATAL_FAILURE(observe(voltageProbe));

    deliver(secondChannel, constantSteps(1.0));

    EXPECT_FALSE(metricsOf(0).has_value());
    EXPECT_TRUE(metricsOf(1).has_value());
    EXPECT_EQ(session->multimeterReading(uuid(multimeter))->state, ReadingState::NoSignal);
}

TEST_F(SessionProbeTests, ProbeOnAWireWithoutPinsHasNoReading)
{
    ASSERT_TRUE(accepts(AddWire{.id = uuid(looseWire), .points = {at(90, 90), at(94, 90)}}));
    ASSERT_TRUE(accepts(MoveProbe{.probe_id = uuid(voltageProbe), .position = at(92, 90)}));
    ASSERT_TRUE(configureMeter([](auto& settings) { settings.probe_id = uuid(voltageProbe); }).ok());
    ASSERT_NO_FATAL_FAILURE(observe(voltageProbe));

    deliver(secondChannel, constantSteps(1.0));

    EXPECT_FALSE(metricsOf(0).has_value());
    EXPECT_TRUE(metricsOf(1).has_value());
    EXPECT_EQ(session->multimeterReading(uuid(multimeter))->state, ReadingState::NoSignal);
}

struct RejectedProbeSource {
    std::string name;
    std::function<void(MultimeterSettings&)> change;
};

void PrintTo(const RejectedProbeSource& rejected, std::ostream* output)
{
    *output << rejected.name;
}

class RejectedProbeSourceTests : public SessionProbeTests,
                                 public ::testing::WithParamInterface<RejectedProbeSource> {};

TEST_P(RejectedProbeSourceTests, MeterSettingIsNamedAndChangesNothing)
{
    const auto result = configureMeter(GetParam().change);

    EXPECT_EQ(result.code, "invalid_setting");
    EXPECT_THAT(result.message, HasSubstr("probe"));
    EXPECT_EQ(session->multimeterSettings(uuid(multimeter)), instruments::defaultMultimeter());
}

INSTANTIATE_TEST_SUITE_P(
    EveryRule, RejectedProbeSourceTests,
    ::testing::Values(
        RejectedProbeSource{"UnknownProbe", [](auto& settings) { settings.probe_id = uuid(absent); }},
        RejectedProbeSource{"ProbeAndSource",
                            [](auto& settings) {
                                settings.probe_id = uuid(voltageProbe);
                                settings.source = ChannelSource{.component_id = uuid(resistor), .pin = "1"};
                            }},
        RejectedProbeSource{"CurrentProbeForVoltage",
                            [](auto& settings) { settings.probe_id = uuid(currentProbe); }},
        RejectedProbeSource{"VoltageProbeForCurrent",
                            [](auto& settings) {
                                settings.function = "current";
                                settings.probe_id = uuid(voltageProbe);
                            }},
        RejectedProbeSource{"ProbeForResistance",
                            [](auto& settings) {
                                settings.function = "resistance";
                                settings.probe_id = uuid(voltageProbe);
                            }}),
    [](const auto& tested) { return tested.param.name; });

TEST_F(SessionProbeTests, ChannelWithAProbeAndASourceIsRejected)
{
    const auto result = configure([](auto& settings) {
        settings.channel_2.probe_id = uuid(voltageProbe);
        settings.channel_2.source = ChannelSource{.component_id = uuid(resistor)};
    });

    EXPECT_EQ(result.code, "invalid_setting");
    EXPECT_EQ(session->oscilloscopeSettings(uuid(oscilloscope)), instruments::defaultOscilloscope());
}

class ActiveProbeSessionTests : public SessionProbeTests,
                                public ::testing::WithParamInterface<SimulationState> {};

TEST_P(ActiveProbeSessionTests, ProbeCommandsAreAcceptedAndPublished)
{
    ASSERT_NO_FATAL_FAILURE(reach(GetParam()));
    std::vector<Event> events;
    const auto subscription = record(events);
    const std::vector<std::string> placed{uuid(added)};

    EXPECT_TRUE(accepts(PlaceProbe{.id = placed[0], .reference = "TP9", .position = onTheLed}));
    EXPECT_TRUE(accepts(MoveProbe{.probe_id = placed[0], .position = onTheSupply}));
    EXPECT_TRUE(accepts(MoveElements{.element_ids = placed, .offset = at(1, 0)}));
    EXPECT_TRUE(accepts(SetProbeLabel{.probe_id = placed[0], .label = "V_out"}));
    EXPECT_TRUE(accepts(DeleteElements{.element_ids = placed}));

    EXPECT_EQ(events, std::vector<Event>(5, Event::CircuitChanged));
    EXPECT_EQ(simulator.netlists.size(), 1U);
    EXPECT_EQ(session->simulation().state, GetParam());
}

INSTANTIATE_TEST_SUITE_P(EveryActiveState, ActiveProbeSessionTests,
                         ::testing::Values(SimulationState::Running, SimulationState::Paused));

TEST_F(SessionProbeTests, ProbeTogetherWithAComponentStaysLockedDuringARun)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    const auto before = session->circuit();
    const std::vector<std::string> mixed{uuid(voltageProbe), uuid(resistor)};

    const auto deletion = session->execute(DeleteElements{.element_ids = mixed});
    const auto movement = session->execute(MoveElements{.element_ids = mixed, .offset = at(1, 0)});

    EXPECT_EQ(deletion.code, "simulation_active");
    EXPECT_EQ(movement.code, "simulation_active");
    EXPECT_EQ(session->circuit(), before);
}

TEST_F(SessionProbeTests, RejectedProbeCommandHasACode)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));

    const auto unmeasured = session->execute(
        PlaceProbe{.id = uuid(added), .reference = "TP9", .target = pinOf(ground, "gnd")});
    const auto unknown = session->execute(MoveProbe{.probe_id = uuid(absent), .position = onTheLed});

    EXPECT_EQ(unmeasured.code, "invalid_probe");
    EXPECT_EQ(unknown.code, "unknown_element");
}

TEST_F(SessionProbeTests, ProbeMovedToAnotherNetEmptiesOnlyItsChannel)
{
    ASSERT_NO_FATAL_FAILURE(observe(voltageProbe));
    deliver(ledAnode, constantSteps(5.0));
    deliver(secondChannel, constantSteps(1.0));

    ASSERT_TRUE(accepts(MoveProbe{.probe_id = uuid(voltageProbe), .position = onTheSupply}));

    EXPECT_FALSE(metricsOf(0).has_value());
    EXPECT_TRUE(metricsOf(1).has_value());
    EXPECT_THAT(simulator.fullSignals, Contains(supply));
    deliver(supply, constantSteps(2.0));
    ASSERT_TRUE(metricsOf(0).has_value());
    EXPECT_DOUBLE_EQ(metricsOf(0)->maximum, 2.0);
}

TEST_F(SessionProbeTests, ProbeMovedToAnotherNetEmptiesTheMeter)
{
    ASSERT_TRUE(configureMeter([](auto& settings) { settings.probe_id = uuid(voltageProbe); }).ok());
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    deliver(ledAnode, constantSteps(5.0));
    ASSERT_EQ(session->multimeterReading(uuid(multimeter))->state, ReadingState::Valid);

    ASSERT_TRUE(accepts(MoveProbe{.probe_id = uuid(voltageProbe), .position = onTheSupply}));

    EXPECT_EQ(session->multimeterReading(uuid(multimeter))->state, ReadingState::NoSignal);
}

TEST_F(SessionProbeTests, ProbeThatKeepsItsNetKeepsTheCapture)
{
    ASSERT_NO_FATAL_FAILURE(observe(voltageProbe));
    deliver(ledAnode, constantSteps(5.0));

    ASSERT_TRUE(accepts(MoveProbe{.probe_id = uuid(voltageProbe), .position = at(8, -5)}));
    ASSERT_TRUE(accepts(SetProbeLabel{.probe_id = uuid(voltageProbe), .label = "V_out"}));

    ASSERT_TRUE(metricsOf(0).has_value());
    EXPECT_DOUBLE_EQ(metricsOf(0)->maximum, 5.0);
}

TEST_F(SessionProbeTests, CurrentProbeMovedToTheOtherPinOnlyHasTheNewSign)
{
    ASSERT_NO_FATAL_FAILURE(observe(currentProbe));
    deliver(resistorCurrent, constantSteps(5e-3));

    ASSERT_TRUE(accepts(MoveProbe{.probe_id = uuid(currentProbe), .target = pinOf(resistor, "2")}));

    EXPECT_FALSE(metricsOf(0).has_value());
    deliver(resistorCurrent, constantSteps(5e-3));
    ASSERT_TRUE(metricsOf(0).has_value());
    EXPECT_DOUBLE_EQ(metricsOf(0)->maximum, -5e-3);
}

TEST_F(SessionProbeTests, ProbeDeletedDuringARunReturnsTheChannelToItsPin)
{
    ASSERT_NO_FATAL_FAILURE(observe(voltageProbe));
    deliver(ledAnode, constantSteps(5.0));

    ASSERT_TRUE(accepts(DeleteElements{.element_ids = {uuid(voltageProbe)}}));

    EXPECT_FALSE(session->oscilloscopeSettings(uuid(oscilloscope))->channel_1.probe_id.has_value());
    EXPECT_FALSE(metricsOf(0).has_value());
    EXPECT_THAT(simulator.fullSignals, Contains(firstChannel));
}

}

}
