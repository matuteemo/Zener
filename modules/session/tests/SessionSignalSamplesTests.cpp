#include "SessionFixture.hpp"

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
using contracts::PauseSimulation;
using contracts::StartSimulation;
using contracts::StopSimulation;

constexpr double tolerance = 1e-9;

std::size_t positiveNetOfSource(const Session& session)
{
    return session.nets().componentPins.at(0).at(0);
}

std::size_t groundNetOfSource(const Session& session)
{
    return session.nets().componentPins.at(0).at(1);
}

TEST_F(SessionTests, VoltageSamplesFollowTheNamedNet)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    simulator.valueSamples["3"] = {{.time = 0.01, .value = 5.0}, {.time = 0.02, .value = 5.0}};

    const auto result = session->samples(NetVoltage{positiveNetOfSource(*session)});

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->size(), 2U);
    EXPECT_DOUBLE_EQ(result->front().time, 0.01);
    EXPECT_NEAR(result->back().value, 5.0, tolerance);
}

TEST_F(SessionTests, CurrentSamplesAreFoundWithDifferentUuidCase)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    simulator.currentSamples["VD1_sense"] = {{.time = 0.01, .value = 0.0}, {.time = 0.02, .value = ledCurrent}};

    const auto result = session->samples(ComponentCurrent{upperCaseUuid(led)});

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->size(), 2U);
    EXPECT_NEAR(result->back().value, ledCurrent, tolerance);
}

TEST_F(SessionTests, MidRunQueryReturnsBufferedHistoryFromTheStart)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    simulator.currentSamples["VD1_sense"] = {{.time = 0.009, .value = 0.0}, {.time = 1.0, .value = ledCurrent}};

    const auto result = session->samples(ComponentCurrent{uuid(led)});

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->size(), 2U);
    EXPECT_LT(result->front().time, 0.02);
    EXPECT_DOUBLE_EQ(result->back().time, 1.0);
}

TEST_F(SessionTests, PausedSimulationKeepsItsSamplesFrozen)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    const std::vector<Sample> recorded{{.time = 0.01, .value = 0.0}, {.time = 0.02, .value = ledCurrent}};
    simulator.currentSamples["VD1_sense"] = recorded;
    ASSERT_TRUE(accepts(PauseSimulation{}));

    const auto first = session->samples(ComponentCurrent{uuid(led)});
    session->advance();
    const auto second = session->samples(ComponentCurrent{uuid(led)});

    ASSERT_TRUE(first.has_value());
    ASSERT_TRUE(second.has_value());
    EXPECT_EQ(*first, recorded);
    EXPECT_EQ(*second, recorded);
}

TEST_F(SessionTests, StoppedSimulationReturnsNoSamplesForAKnownSignal)
{
    const auto result = session->samples(ComponentCurrent{uuid(led)});

    ASSERT_TRUE(result.has_value());
    EXPECT_TRUE(result->empty());
}

TEST_F(SessionTests, FailedSimulationReturnsNoSamplesForAKnownSignal)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    simulator.currentSamples["VD1_sense"] = {{.time = 0.01, .value = ledCurrent}};
    advanceTo(SimulationState::Failed);

    const auto result = session->samples(ComponentCurrent{uuid(led)});

    ASSERT_TRUE(result.has_value());
    EXPECT_TRUE(result->empty());
}

TEST_F(SessionTests, NewRunClearsSamplesOfThePreviousRun)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    simulator.currentSamples["VD1_sense"] = {{.time = 0.01, .value = ledCurrent}};
    ASSERT_TRUE(accepts(StopSimulation{}));

    ASSERT_TRUE(accepts(StartSimulation{}));

    const auto result = session->samples(ComponentCurrent{uuid(led)});
    ASSERT_TRUE(result.has_value());
    EXPECT_TRUE(result->empty());
}

TEST_F(SessionTests, QueryDoesNotAlterCircuitOrSimulation)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    const auto circuitBefore = session->circuit();
    const auto simulationBefore = session->simulation();

    const auto valid = session->samples(ComponentCurrent{uuid(led)});
    const auto invalid = session->samples(ComponentCurrent{uuid(absent)});

    EXPECT_TRUE(valid.has_value());
    EXPECT_FALSE(invalid.has_value());
    EXPECT_EQ(session->circuit(), circuitBefore);
    EXPECT_EQ(session->simulation(), simulationBefore);
}

struct InvalidSignalCase {
    std::string name;
    Signal (*make)(const Session&);
};

void PrintTo(const InvalidSignalCase& signalCase, std::ostream* output)
{
    *output << signalCase.name;
}

constexpr std::array allStates{SimulationState::Stopped, SimulationState::Running, SimulationState::Paused,
                               SimulationState::Failed};
constexpr std::array<const char*, 4> stateNames{"Stopped", "Running", "Paused", "Failed"};

class InvalidSignalSessionTests : public SessionTests,
                                  public ::testing::WithParamInterface<std::tuple<InvalidSignalCase, std::size_t>> {};

TEST_P(InvalidSignalSessionTests, InvalidSignalReturnsNulloptInEveryState)
{
    ASSERT_TRUE(accepts(AddWire{.id = uuid(added), .points = {at(20, 0), at(22, 0)}}));
    const auto& [signalCase, stateIndex] = GetParam();
    ASSERT_NO_FATAL_FAILURE(reach(allStates.at(stateIndex)));

    const auto known = session->samples(ComponentCurrent{uuid(led)});
    const auto invalid = session->samples(signalCase.make(*session));

    EXPECT_TRUE(known.has_value());
    EXPECT_EQ(invalid, std::nullopt);
}

INSTANTIATE_TEST_SUITE_P(
    EveryInvalidKind, InvalidSignalSessionTests,
    ::testing::Combine(
        ::testing::Values(
            InvalidSignalCase{"NetOutOfRange", [](const Session&) -> Signal { return NetVoltage{999}; }},
            InvalidSignalCase{"PinlessWireNet",
                              [](const Session& current) -> Signal { return NetVoltage{current.nets().wires.back()}; }},
            InvalidSignalCase{"GroundNet",
                              [](const Session& current) -> Signal { return NetVoltage{groundNetOfSource(current)}; }},
            InvalidSignalCase{"UnknownComponent", [](const Session&) -> Signal { return ComponentCurrent{uuid(absent)}; }},
            InvalidSignalCase{"GroundComponent", [](const Session&) -> Signal { return ComponentCurrent{uuid(ground)}; }}),
        ::testing::Range(std::size_t{0}, allStates.size())),
    [](const auto& tested) {
        return std::get<0>(tested.param).name + "While" + stateNames.at(std::get<1>(tested.param));
    });

}

}
