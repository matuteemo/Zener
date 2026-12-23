#include "SessionFixture.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <ostream>
#include <string>
#include <tuple>
#include <vector>

namespace zener::session::samples {

namespace {

using contracts::AddWire;
using contracts::Command;
using contracts::DeleteElements;
using contracts::MoveElements;
using contracts::PauseSimulation;
using contracts::ResumeSimulation;
using contracts::SetParameters;
using contracts::SetSwitch;
using contracts::StartSimulation;
using contracts::StopSimulation;
using ::testing::Contains;
using ::testing::EndsWith;
using ::testing::StartsWith;

constexpr double tolerance = 1e-9;

TEST_F(SessionTests, FullCycleReportsEachState)
{
    std::vector<SimulationState> states;

    for (const Command& command :
         std::vector<Command>{StartSimulation{}, PauseSimulation{}, ResumeSimulation{}, StopSimulation{}}) {
        EXPECT_TRUE(accepts(command));
        states.push_back(session->simulation().state);
    }

    EXPECT_EQ(states, (std::vector{SimulationState::Running, SimulationState::Paused, SimulationState::Running,
                                   SimulationState::Stopped}));
}

TEST_F(SessionTests, StartSendsTheNetlistOfTheCircuit)
{
    ASSERT_TRUE(accepts(StartSimulation{}));

    ASSERT_EQ(simulator.netlists.size(), 1U);
    EXPECT_THAT(simulator.netlists.front(), Contains(AllOf(StartsWith("RR1 "), EndsWith(" 220"))));
}

TEST_F(SessionTests, RunningSimulationReportsItsSpeed)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));

    EXPECT_DOUBLE_EQ(session->simulation().percentRealTime, 100.0);
}

TEST_F(SessionTests, PauseIsVisibleBeforeAdvancing)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));

    ASSERT_TRUE(accepts(PauseSimulation{}));

    EXPECT_EQ(session->simulation().state, SimulationState::Paused);
    EXPECT_DOUBLE_EQ(session->simulation().percentRealTime, 0.0);
}

TEST_F(SessionTests, FailureHasAnErrorAndKeepsTheCircuit)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    const auto circuit = session->circuit();

    advanceTo(SimulationState::Failed);

    EXPECT_EQ(session->simulation().state, SimulationState::Failed);
    EXPECT_FALSE(session->simulation().lastError.empty());
    EXPECT_EQ(session->circuit(), circuit);
}

TEST_F(SessionTests, StartAfterAFailureRunsAgainWithoutTheError)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Failed));

    ASSERT_TRUE(accepts(StartSimulation{}));

    EXPECT_EQ(session->simulation().state, SimulationState::Running);
    EXPECT_TRUE(session->simulation().lastError.empty());
    EXPECT_EQ(simulator.netlists.size(), 2U);
}

TEST_F(SessionTests, StopAfterAFailureClearsTheError)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Failed));

    ASSERT_TRUE(accepts(StopSimulation{}));

    EXPECT_EQ(session->simulation().state, SimulationState::Stopped);
    EXPECT_TRUE(session->simulation().lastError.empty());
}

TEST_F(SessionTests, SimulatorThatCannotStartIsRejectedWithoutChanges)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Failed));
    const auto before = session->simulation();
    std::vector<Event> events;
    const auto subscription = record(events);
    simulator.isMissing = true;

    const auto result = session->execute(StartSimulation{});

    EXPECT_EQ(result.code, "simulator_unavailable");
    EXPECT_FALSE(result.message.empty());
    EXPECT_EQ(session->simulation(), before);
    EXPECT_TRUE(events.empty());
}

TEST_F(SessionTests, NewSwitchIsOpen)
{
    EXPECT_FALSE(session->simulation().switchClosed.at(uuid(switchNumber)));
}

TEST_F(SessionTests, SwitchOperatedDuringARunReachesTheSimulatorWithoutARestart)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));

    ASSERT_TRUE(accepts(setSwitch(true)));
    const double closed = simulator.inputs.at("VS1_control");
    ASSERT_TRUE(accepts(setSwitch(false)));
    const double open = simulator.inputs.at("VS1_control");

    EXPECT_DOUBLE_EQ(closed, 1.0);
    EXPECT_DOUBLE_EQ(open, 0.0);
    EXPECT_EQ(simulator.netlists.size(), 1U);
}

TEST_F(SessionTests, SwitchKeepsItsPositionBetweenRuns)
{
    ASSERT_TRUE(accepts(setSwitch(true)));
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    ASSERT_DOUBLE_EQ(simulator.inputs.at("VS1_control"), 1.0);
    ASSERT_TRUE(accepts(StopSimulation{}));

    ASSERT_TRUE(accepts(StartSimulation{}));

    EXPECT_TRUE(session->simulation().switchClosed.at(uuid(switchNumber)));
    EXPECT_DOUBLE_EQ(simulator.inputs.at("VS1_control"), 1.0);
}

TEST_F(SessionTests, SwitchIsFoundInAnyLetterCase)
{
    ASSERT_TRUE(accepts(SetSwitch{.component_id = upperCaseUuid(switchNumber), .closed = true}));

    EXPECT_EQ(session->simulation().switchClosed, (std::map<std::string, bool>{{uuid(switchNumber), true}}));
}

TEST_F(SessionTests, DeletedSwitchIsNotReported)
{
    ASSERT_TRUE(accepts(setSwitch(true)));

    ASSERT_TRUE(accepts(DeleteElements{.element_ids = {upperCaseUuid(switchNumber)}}));

    EXPECT_TRUE(session->simulation().switchClosed.empty());
}

TEST_F(SessionTests, SwitchPlacedWithTheIdOfADeletedOneIsOpen)
{
    ASSERT_TRUE(accepts(setSwitch(true)));
    ASSERT_TRUE(accepts(DeleteElements{.element_ids = {uuid(switchNumber)}}));

    ASSERT_TRUE(accepts(place(switchNumber, "S1", "switch", at(2, -2))));

    EXPECT_FALSE(session->simulation().switchClosed.at(uuid(switchNumber)));
}

class LitLedSessionTests : public SessionTests {
protected:
    void SetUp() override
    {
        ASSERT_NO_FATAL_FAILURE(SessionTests::SetUp());
        ASSERT_NO_FATAL_FAILURE(light());
    }

    void light()
    {
        ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
        simulator.currents["VD1_sense"] = ledCurrent;
        session->advance();
    }

    double brightness() const { return session->simulation().brightness.at(uuid(led)); }
};

TEST_F(LitLedSessionTests, BrightnessFollowsTheCurrentOfTheLed)
{
    EXPECT_NEAR(brightness(), 0.6375, tolerance);
}

TEST_F(LitLedSessionTests, BrightnessIsHalvedWhenTheNominalCurrentDoubles)
{
    const double usual = brightness();
    ASSERT_TRUE(accepts(StopSimulation{}));
    ASSERT_TRUE(accepts(SetParameters{.component_id = uuid(led), .parameters = {{"nominal_current", 0.04}}}));

    ASSERT_NO_FATAL_FAILURE(light());

    EXPECT_NEAR(brightness(), usual / 2.0, tolerance);
}

TEST_F(LitLedSessionTests, PausedLedKeepsItsBrightness)
{
    ASSERT_TRUE(accepts(PauseSimulation{}));

    EXPECT_NEAR(brightness(), 0.6375, tolerance);
    EXPECT_DOUBLE_EQ(session->simulation().percentRealTime, 0.0);
}

TEST_F(LitLedSessionTests, StoppedLedIsDark)
{
    ASSERT_TRUE(accepts(StopSimulation{}));

    EXPECT_DOUBLE_EQ(brightness(), 0.0);
    EXPECT_DOUBLE_EQ(session->simulation().percentRealTime, 0.0);
}

TEST_F(LitLedSessionTests, LedOfAFailedRunIsDark)
{
    advanceTo(SimulationState::Failed);

    EXPECT_EQ(session->simulation().state, SimulationState::Failed);
    EXPECT_DOUBLE_EQ(brightness(), 0.0);
    EXPECT_DOUBLE_EQ(session->simulation().percentRealTime, 0.0);
}

TEST_F(LitLedSessionTests, LedWithoutReadingsIsDark)
{
    simulator.currents.clear();

    session->advance();

    EXPECT_DOUBLE_EQ(brightness(), 0.0);
}

constexpr std::array allStates{SimulationState::Stopped, SimulationState::Running, SimulationState::Paused,
                               SimulationState::Failed};
constexpr std::array<const char*, 4> stateNames{"Stopped", "Running", "Paused", "Failed"};

struct CommandRule {
    std::string name;
    Command command;
    std::array<std::string, 4> codes;
};

void PrintTo(const CommandRule& rule, std::ostream* output)
{
    *output << rule.name;
}

const std::array<std::string, 4> onlyWhileInactive{"", "simulation_active", "simulation_active", ""};
const std::string notRunning{"simulation_not_running"};
const std::string notPaused{"simulation_not_paused"};

class CommandByStateSessionTests : public SessionTests,
                                   public ::testing::WithParamInterface<std::tuple<CommandRule, std::size_t>> {};

TEST_P(CommandByStateSessionTests, CodeFollowsTheState)
{
    const auto& [rule, state] = GetParam();
    ASSERT_NO_FATAL_FAILURE(reach(allStates.at(state)));

    const auto result = session->execute(rule.command);

    EXPECT_EQ(result.code, rule.codes.at(state)) << result.message;
}

INSTANTIATE_TEST_SUITE_P(
    EveryCell, CommandByStateSessionTests,
    ::testing::Combine(
        ::testing::Values(
            CommandRule{"Start", StartSimulation{}, onlyWhileInactive},
            CommandRule{"Pause", PauseSimulation{}, {notRunning, "", notRunning, notRunning}},
            CommandRule{"Resume", ResumeSimulation{}, {notPaused, notPaused, "", notPaused}},
            CommandRule{"Stop", StopSimulation{}, {notRunning, "", "", ""}},
            CommandRule{"Place", place(added, "R2", "resistor", at(20, 0)), onlyWhileInactive},
            CommandRule{"AddWire", AddWire{.id = uuid(added), .points = {at(20, 0), at(21, 0)}}, onlyWhileInactive},
            CommandRule{"Move", MoveElements{.element_ids = {uuid(led)}, .offset = at(0, 1)}, onlyWhileInactive},
            CommandRule{"Delete", DeleteElements{.element_ids = {uuid(led)}}, onlyWhileInactive},
            CommandRule{"SetParameters",
                        SetParameters{.component_id = uuid(resistor), .parameters = {{"resistance", 330.0}}},
                        onlyWhileInactive},
            CommandRule{"SetSwitch", setSwitch(true), {"", "", "", ""}}),
        ::testing::Range(std::size_t{0}, allStates.size())),
    [](const auto& tested) {
        return std::get<0>(tested.param).name + "While" + stateNames.at(std::get<1>(tested.param));
    });

}

}
