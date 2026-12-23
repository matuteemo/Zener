#include "SessionFixture.hpp"

#include <gtest/gtest.h>

#include <limits>
#include <string>
#include <vector>

namespace zener::session::samples {

namespace {

using contracts::AddWire;
using contracts::DeleteElements;
using contracts::SetWiper;
using contracts::StartSimulation;
using contracts::StopSimulation;

constexpr int potentiometer = added;
constexpr int wireToWiper = 8;
constexpr int secondWire = 10;

SetWiper moveTo(double position)
{
    return {.component_id = uuid(potentiometer), .position = position};
}

class SessionWiperTests : public SessionTests {
protected:
    void SetUp() override
    {
        ASSERT_NO_FATAL_FAILURE(SessionTests::SetUp());
        ASSERT_TRUE(accepts(place(potentiometer, "RV1", "potentiometer", at(0, 10))));
        ASSERT_TRUE(accepts(AddWire{.id = uuid(wireToWiper), .points = {at(-2, 10), at(-2, 8), at(0, 8)}}));
        ASSERT_TRUE(accepts(AddWire{.id = uuid(secondWire), .points = {at(2, 10), at(2, 8), at(0, 8)}}));
    }

    double position() const { return session->simulation().wiperPosition.at(uuid(potentiometer)); }
};

TEST_F(SessionWiperTests, NewWiperIsAtTheCenter)
{
    const auto view = session->simulation();

    EXPECT_EQ(view.wiperPosition.size(), 1U);
    EXPECT_DOUBLE_EQ(position(), 0.5);
    EXPECT_FALSE(view.switchClosed.contains(uuid(potentiometer)));
}

TEST_F(SessionWiperTests, StartSendsTheCenterToTheSimulator)
{
    const bool started = accepts(StartSimulation{});

    EXPECT_TRUE(started);
    EXPECT_DOUBLE_EQ(simulator.inputs.at("VRV1_control"), 0.5);
}

TEST_F(SessionWiperTests, MovementDuringARunReachesTheSimulatorWithoutARestart)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));

    const bool moved = accepts(moveTo(0.25));

    EXPECT_TRUE(moved);
    EXPECT_DOUBLE_EQ(simulator.inputs.at("VRV1_control"), 0.25);
    EXPECT_DOUBLE_EQ(position(), 0.25);
    EXPECT_EQ(simulator.netlists.size(), 1U);
}

TEST_F(SessionWiperTests, PositionIsKeptBetweenRuns)
{
    ASSERT_TRUE(accepts(moveTo(0.25)));
    ASSERT_TRUE(accepts(StartSimulation{}));
    ASSERT_TRUE(accepts(StopSimulation{}));

    ASSERT_TRUE(accepts(StartSimulation{}));

    EXPECT_DOUBLE_EQ(simulator.inputs.at("VRV1_control"), 0.25);
    EXPECT_DOUBLE_EQ(position(), 0.25);
}

TEST_F(SessionWiperTests, UuidInUpperCaseMovesTheWiper)
{
    const bool moved = accepts(SetWiper{.component_id = upperCaseUuid(potentiometer), .position = 0.75});

    EXPECT_TRUE(moved);
    EXPECT_DOUBLE_EQ(position(), 0.75);
}

TEST_F(SessionWiperTests, MovementPublishesOneEvent)
{
    std::vector<Event> events;
    const auto subscription = record(events);

    const bool moved = accepts(moveTo(0.25));

    EXPECT_TRUE(moved);
    EXPECT_EQ(events, (std::vector<Event>{Event::WiperMoved}));
}

TEST_F(SessionWiperTests, SamePositionPublishesNothing)
{
    std::vector<Event> events;
    const auto subscription = record(events);

    const bool accepted = accepts(moveTo(0.5));

    EXPECT_TRUE(accepted);
    EXPECT_TRUE(events.empty());
}

TEST_F(SessionWiperTests, ReplacedPotentiometerStartsAtTheCenter)
{
    ASSERT_TRUE(accepts(moveTo(0.25)));
    ASSERT_TRUE(accepts(DeleteElements{.element_ids = {uuid(potentiometer)}}));

    const bool placed = accepts(place(potentiometer, "RV1", "potentiometer", at(0, 10)));

    EXPECT_TRUE(placed);
    EXPECT_DOUBLE_EQ(position(), 0.5);
}

class WiperEndSessionTests : public SessionWiperTests, public ::testing::WithParamInterface<double> {};

TEST_P(WiperEndSessionTests, EndOfTheTravelIsAccepted)
{
    const bool moved = accepts(moveTo(GetParam()));

    EXPECT_TRUE(moved);
    EXPECT_DOUBLE_EQ(position(), GetParam());
}

INSTANTIATE_TEST_SUITE_P(BothEnds, WiperEndSessionTests, ::testing::Values(0.0, 1.0));

class WiperRangeSessionTests : public SessionWiperTests, public ::testing::WithParamInterface<double> {};

TEST_P(WiperRangeSessionTests, PositionOutOfRangeIsRejectedWithoutAnyChange)
{
    std::vector<Event> events;
    const auto subscription = record(events);

    const auto result = session->execute(moveTo(GetParam()));

    EXPECT_EQ(result.code, "invalid_position");
    EXPECT_FALSE(result.message.empty());
    EXPECT_DOUBLE_EQ(position(), 0.5);
    EXPECT_TRUE(events.empty());
}

INSTANTIATE_TEST_SUITE_P(EveryKind, WiperRangeSessionTests,
                         ::testing::Values(-0.1, 1.1, std::numeric_limits<double>::infinity(),
                                           std::numeric_limits<double>::quiet_NaN()));

TEST_F(SessionWiperTests, ComponentWithoutAWiperIsRejected)
{
    const auto result = session->execute(SetWiper{.component_id = uuid(switchNumber), .position = 0.25});

    EXPECT_EQ(result.code, "not_a_potentiometer");
    EXPECT_FALSE(result.message.empty());
}

TEST_F(SessionWiperTests, UnknownComponentIsRejected)
{
    const auto result = session->execute(SetWiper{.component_id = uuid(absent), .position = 0.25});

    EXPECT_EQ(result.code, "unknown_component");
    EXPECT_FALSE(result.message.empty());
}

}

}
