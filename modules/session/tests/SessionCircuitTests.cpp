#include "SessionFixture.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <ostream>
#include <string>
#include <vector>

#if __has_include(<zener/schematic/Schematic.hpp>) || __has_include(<zener/library/ComponentLibrary.hpp>) \
    || __has_include(<zener/sim/SpiceSimulator.hpp>)
#error "session exposes the headers of a domain module"
#endif

namespace zener::session::samples {

namespace {

using contracts::AddWire;
using contracts::Command;
using contracts::Component;
using contracts::DeleteElements;
using contracts::MoveElements;
using contracts::PauseSimulation;
using contracts::ResumeSimulation;
using contracts::SetParameters;
using contracts::SetSwitch;
using contracts::StartSimulation;
using contracts::StopSimulation;
using contracts::Wire;

TEST_F(SessionTests, SampleCommandsPlaceFiveComponentsAndAWire)
{
    const auto circuit = session->circuit();

    EXPECT_EQ(circuit.components.size(), 5U);
    EXPECT_EQ(circuit.wires, (std::vector<Wire>{{.id = uuid(returnWire), .points = {at(12, -2), at(12, 2), at(0, 2)}}}));
}

TEST_F(SessionTests, QueriedComponentHasItsDataAndItsPinsInTheCircuit)
{
    auto placement = place(added, "R2", "resistor", at(20, 10), {{"resistance", 47.0}});
    placement.rotation = 90;
    ASSERT_TRUE(accepts(placement));

    const auto component = session->circuit().components.back();

    const Component expected{.id = uuid(added),
                             .library_id = "resistor",
                             .reference = "R2",
                             .position = at(20, 10),
                             .rotation = 90,
                             .parameters = {{"resistance", 47.0}},
                             .pins = {{.name = "1", .position = at(20, 8)}, {.name = "2", .position = at(20, 12)}}};
    EXPECT_EQ(component, expected);
}

TEST_F(SessionTests, NetsAreEqualOnlyForConnectedElements)
{
    const auto nets = session->nets();

    ASSERT_EQ(nets.componentPins.size(), 5U);
    ASSERT_EQ(nets.wires.size(), 1U);
    const auto& groundPins = nets.componentPins[1];
    const auto& resistorPins = nets.componentPins[3];
    const auto& ledPins = nets.componentPins[4];
    EXPECT_EQ(ledPins.at(1), groundPins.at(0));
    EXPECT_EQ(ledPins.at(1), nets.wires[0]);
    EXPECT_NE(resistorPins.at(0), resistorPins.at(1));
}

TEST_F(SessionTests, MovedElementChangesItsPosition)
{
    const auto result = session->execute(MoveElements{.element_ids = {uuid(resistor)}, .offset = at(0, -3)});

    EXPECT_TRUE(result.ok()) << result.message;
    EXPECT_EQ(session->circuit().components.at(3).position, at(6, -5));
}

TEST_F(SessionTests, DeletedElementsLeaveTheCircuit)
{
    const auto result = session->execute(DeleteElements{.element_ids = {uuid(led), uuid(returnWire)}});

    EXPECT_TRUE(result.ok()) << result.message;
    EXPECT_EQ(session->circuit().components.size(), 4U);
    EXPECT_TRUE(session->circuit().wires.empty());
}

TEST_F(SessionTests, ChangedParameterIsInTheCircuit)
{
    const auto result =
        session->execute(SetParameters{.component_id = uuid(resistor), .parameters = {{"resistance", 330.0}}});

    EXPECT_TRUE(result.ok()) << result.message;
    EXPECT_DOUBLE_EQ(session->circuit().components.at(3).parameters.at("resistance"), 330.0);
}

TEST_F(SessionTests, StartWithoutGroundIsRejectedAsInvalidCircuit)
{
    ASSERT_TRUE(accepts(DeleteElements{.element_ids = {uuid(ground)}}));
    std::vector<Event> events;
    const auto subscription = record(events);

    const auto result = session->execute(StartSimulation{});

    EXPECT_EQ(result.code, "invalid_circuit");
    EXPECT_FALSE(result.message.empty());
    EXPECT_EQ(session->simulation().state, SimulationState::Stopped);
    EXPECT_TRUE(simulator.netlists.empty());
    EXPECT_TRUE(events.empty());
}

struct RejectedCommand {
    std::string name;
    SimulationState state;
    Command command;
    std::string code;
};

void PrintTo(const RejectedCommand& rejected, std::ostream* output)
{
    *output << rejected.name;
}

class RejectedCommandSessionTests : public SessionTests, public ::testing::WithParamInterface<RejectedCommand> {};

TEST_P(RejectedCommandSessionTests, RejectionHasACodeAndChangesNothing)
{
    ASSERT_NO_FATAL_FAILURE(reach(GetParam().state));
    const auto circuit = session->circuit();
    const auto simulation = session->simulation();
    std::vector<Event> events;
    const auto subscription = record(events);

    const auto result = session->execute(GetParam().command);

    EXPECT_FALSE(result.ok());
    EXPECT_EQ(result.code, GetParam().code);
    EXPECT_FALSE(result.message.empty());
    EXPECT_EQ(session->circuit(), circuit);
    EXPECT_EQ(session->simulation(), simulation);
    EXPECT_TRUE(events.empty());
}

SetParameters setResistance(int number, double value)
{
    return {.component_id = uuid(number), .parameters = {{"resistance", value}}};
}

constexpr auto stopped = SimulationState::Stopped;
constexpr auto farthest = std::numeric_limits<std::int64_t>::max();

INSTANTIATE_TEST_SUITE_P(
    EveryCode, RejectedCommandSessionTests,
    ::testing::Values(
        RejectedCommand{"PauseWithoutARun", stopped, PauseSimulation{}, "simulation_not_running"},
        RejectedCommand{"StopWithoutARun", stopped, StopSimulation{}, "simulation_not_running"},
        RejectedCommand{"ResumeOfARunThatIsNotPaused", SimulationState::Running, ResumeSimulation{},
                        "simulation_not_paused"},
        RejectedCommand{"ResumeAfterAFailure", SimulationState::Failed, ResumeSimulation{}, "simulation_not_paused"},
        RejectedCommand{"StartWhilePaused", SimulationState::Paused, StartSimulation{}, "simulation_active"},
        RejectedCommand{"PlacementDuringARun", SimulationState::Running, place(added, "R2", "resistor", at(20, 0)),
                        "simulation_active"},
        RejectedCommand{"RepeatedReference", stopped, place(added, "R1", "resistor", at(20, 0)), "invalid_component"},
        RejectedCommand{"UnknownLibraryId", stopped, place(added, "X1", "missing", at(20, 0)), "invalid_component"},
        RejectedCommand{"DiagonalWire", stopped, AddWire{.id = uuid(added), .points = {at(0, 0), at(1, 1)}},
                        "invalid_wire"},
        RejectedCommand{"NegativeResistance", stopped, setResistance(resistor, -1.0), "invalid_component"},
        RejectedCommand{"UnknownParameter", stopped, setResistance(source, 1.0), "invalid_component"},
        RejectedCommand{"ParametersOfAnUnknownElement", stopped, setResistance(absent, 1.0), "unknown_element"},
        RejectedCommand{"MovementOfAnUnknownElement", stopped,
                        MoveElements{.element_ids = {uuid(led), uuid(absent)}, .offset = at(1, 0)}, "unknown_element"},
        RejectedCommand{"DeletionOfAnUnknownElement", stopped,
                        DeleteElements{.element_ids = {uuid(led), uuid(absent)}}, "unknown_element"},
        RejectedCommand{"MovementOutOfRange", stopped,
                        MoveElements{.element_ids = {uuid(led)}, .offset = {.x = farthest, .y = 0}},
                        "invalid_circuit"},
        RejectedCommand{"ComponentThatIsNotASwitch", stopped,
                        SetSwitch{.component_id = uuid(resistor), .closed = true}, "not_a_switch"},
        RejectedCommand{"SwitchThatDoesNotExist", stopped, SetSwitch{.component_id = uuid(absent), .closed = true},
                        "unknown_component"}),
    [](const auto& tested) { return tested.param.name; });

}

}
