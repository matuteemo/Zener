#include "SessionFixture.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <ostream>
#include <string>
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
using contracts::StartSimulation;
using contracts::StopSimulation;

using Events = std::vector<Event>;

struct ExpectedEvents {
    std::string name;
    SimulationState state;
    Command command;
    Events events;
};

void PrintTo(const ExpectedEvents& expected, std::ostream* output)
{
    *output << expected.name;
}

class EventsOfACommandSessionTests : public SessionTests, public ::testing::WithParamInterface<ExpectedEvents> {};

TEST_P(EventsOfACommandSessionTests, AcceptedCommandPublishesWhatChanged)
{
    ASSERT_NO_FATAL_FAILURE(reach(GetParam().state));
    Events events;
    const auto subscription = record(events);

    const auto result = session->execute(GetParam().command);

    EXPECT_TRUE(result.ok()) << result.message;
    EXPECT_EQ(events, GetParam().events);
}

SetParameters setResistance(double value)
{
    return {.component_id = uuid(resistor), .parameters = {{"resistance", value}}};
}

INSTANTIATE_TEST_SUITE_P(
    EveryKind, EventsOfACommandSessionTests,
    ::testing::Values(
        ExpectedEvents{"Place", SimulationState::Stopped, place(added, "R2", "resistor", at(20, 0)),
                       {Event::CircuitChanged}},
        ExpectedEvents{"AddWire", SimulationState::Stopped,
                       AddWire{.id = uuid(added), .points = {at(20, 0), at(21, 0)}}, {Event::CircuitChanged}},
        ExpectedEvents{"Move", SimulationState::Stopped,
                       MoveElements{.element_ids = {uuid(led)}, .offset = at(0, 1)}, {Event::CircuitChanged}},
        ExpectedEvents{"Delete", SimulationState::Stopped, DeleteElements{.element_ids = {uuid(switchNumber)}},
                       {Event::CircuitChanged}},
        ExpectedEvents{"SetParameters", SimulationState::Stopped, setResistance(330.0), {Event::CircuitChanged}},
        ExpectedEvents{"Start", SimulationState::Stopped, StartSimulation{}, {Event::SimulationStateChanged}},
        ExpectedEvents{"Pause", SimulationState::Running, PauseSimulation{}, {Event::SimulationStateChanged}},
        ExpectedEvents{"Resume", SimulationState::Paused, ResumeSimulation{}, {Event::SimulationStateChanged}},
        ExpectedEvents{"Stop", SimulationState::Running, StopSimulation{}, {Event::SimulationStateChanged}},
        ExpectedEvents{"SetSwitch", SimulationState::Stopped, setSwitch(true), {Event::SwitchChanged}},
        ExpectedEvents{"OpenSwitchThatIsOpen", SimulationState::Stopped, setSwitch(false), {}},
        ExpectedEvents{"MoveByZero", SimulationState::Stopped,
                       MoveElements{.element_ids = {uuid(led)}, .offset = at(0, 0)}, {}},
        ExpectedEvents{"DeleteNothing", SimulationState::Stopped, DeleteElements{}, {}},
        ExpectedEvents{"SameParameters", SimulationState::Stopped, setResistance(220.0), {}}),
    [](const auto& tested) { return tested.param.name; });

TEST_F(SessionTests, ClosedSwitchClosedAgainPublishesNothing)
{
    ASSERT_TRUE(accepts(setSwitch(true)));
    Events events;
    const auto subscription = record(events);

    const auto result = session->execute(setSwitch(true));

    EXPECT_TRUE(result.ok()) << result.message;
    EXPECT_TRUE(events.empty());
}

TEST_F(SessionTests, FailureWhileAdvancingIsPublishedOnce)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    Events events;
    const auto subscription = record(events);

    advanceTo(SimulationState::Failed);
    session->advance();

    EXPECT_EQ(events, Events{Event::SimulationStateChanged});
}

TEST_F(SessionTests, NaturalEndOfARunIsPublished)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    Events events;
    const auto subscription = record(events);

    advanceTo(SimulationState::Stopped);

    EXPECT_EQ(events, Events{Event::SimulationStateChanged});
    EXPECT_EQ(session->simulation().state, SimulationState::Stopped);
}

TEST_F(SessionTests, FailureFoundByAPauseIsAcceptedAndPublishedOnce)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    Events events;
    const auto subscription = record(events);
    simulator.outcomeOfNextCall = SimulationState::Failed;

    const auto result = session->execute(PauseSimulation{});
    session->advance();

    EXPECT_TRUE(result.ok()) << result.message;
    EXPECT_EQ(session->simulation().state, SimulationState::Failed);
    EXPECT_EQ(events, Events{Event::SimulationStateChanged});
}

TEST_F(SessionTests, StateIsAlreadyVisibleFromTheEvent)
{
    std::optional<SimulationState> seen;
    const auto subscription = session->subscribe([&](const Event&) { seen = session->simulation().state; });

    ASSERT_TRUE(accepts(StartSimulation{}));

    EXPECT_EQ(seen, SimulationState::Running);
}

TEST_F(SessionTests, EndedSubscriptionReceivesNothingMore)
{
    Events events;
    auto subscription = record(events);
    ASSERT_TRUE(accepts(StartSimulation{}));

    subscription.reset();
    ASSERT_TRUE(accepts(StopSimulation{}));

    EXPECT_EQ(events, Events{Event::SimulationStateChanged});
}

TEST_F(SessionTests, SubscriptionEndedFromItsEventDoesNotAffectTheOthers)
{
    int ownEvents = 0;
    Events events;
    Subscription own;
    own = session->subscribe([&](const Event&) {
        ++ownEvents;
        own.reset();
    });
    const auto other = record(events);

    ASSERT_TRUE(accepts(StartSimulation{}));
    ASSERT_TRUE(accepts(StopSimulation{}));

    EXPECT_EQ(ownEvents, 1);
    EXPECT_EQ(events, (Events{Event::SimulationStateChanged, Event::SimulationStateChanged}));
}

TEST_F(SessionTests, SubscriptionMadeFromAnEventStartsWithTheNextOne)
{
    Events addedEvents;
    Events otherEvents;
    Subscription added;
    auto ended = session->subscribe([](const Event&) {});
    const auto adding = session->subscribe([&](const Event&) {
        if (!added) {
            added = record(addedEvents);
        }
    });
    const auto other = record(otherEvents);
    ended.reset();

    ASSERT_TRUE(accepts(StartSimulation{}));
    ASSERT_TRUE(accepts(StopSimulation{}));

    EXPECT_EQ(addedEvents, Events{Event::SimulationStateChanged});
    EXPECT_EQ(otherEvents, (Events{Event::SimulationStateChanged, Event::SimulationStateChanged}));
}

TEST_F(SessionTests, SubscriptionCanOutliveTheSession)
{
    Events events;
    auto subscription = record(events);
    ASSERT_TRUE(accepts(StartSimulation{}));

    session.reset();
    subscription.reset();

    EXPECT_EQ(events, Events{Event::SimulationStateChanged});
}

}

}
