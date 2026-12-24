#include "SessionFixture.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <vector>

namespace zener::session::samples {

namespace {

using contracts::DeleteElements;
using contracts::StartSimulation;
using contracts::StopSimulation;
using contracts::WatchedLimit;
using ::testing::ElementsAre;
using ::testing::IsEmpty;

class SessionOverloadTests : public SessionTests {
protected:
    void SetUp() override
    {
        ASSERT_NO_FATAL_FAILURE(SessionTests::SetUp());
        ASSERT_TRUE(accepts(place(added, "R2", "rated_resistor", at(6, -2))));
        ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    }

    void report(double time, double value)
    {
        simulator.overloads = {{.limit = 0, .time = time, .value = value}};
        session->advance();
    }

    static Overload overloadOf(double highest, double firstTime)
    {
        return {.componentId = uuid(added),
                .name = "power",
                .quantity = "power",
                .maximum = 0.25,
                .highest = highest,
                .firstTime = firstTime};
    }
};

TEST_F(SessionOverloadTests, StartSendsTheLimitsOfTheCircuit)
{
    const WatchedLimit expected{.componentId = uuid(added),
                                .name = "power",
                                .quantity = "power",
                                .signal = "@rR2[p]",
                                .maximum = 0.25};

    EXPECT_THAT(simulator.limits, ElementsAre(expected));
}

TEST_F(SessionOverloadTests, ReportedLimitIsReturnedWithItsComponent)
{
    report(0.7, 0.3);

    EXPECT_THAT(session->overloads(), ElementsAre(overloadOf(0.3, 0.7)));
}

TEST_F(SessionOverloadTests, HigherValueKeepsTheFirstTime)
{
    report(0.7, 0.3);

    report(0.8, 0.4);

    EXPECT_THAT(session->overloads(), ElementsAre(overloadOf(0.4, 0.7)));
}

TEST_F(SessionOverloadTests, OnlyAnAdvanceWithOverloadsPublishesTheirEvent)
{
    std::vector<Event> events;
    const auto subscription = record(events);

    report(0.7, 0.3);
    session->advance();

    EXPECT_THAT(events, ElementsAre(Event::OverloadsChanged));
}

TEST_F(SessionOverloadTests, RepeatedValuePublishesNoEvent)
{
    report(0.7, 0.3);
    std::vector<Event> events;
    const auto subscription = record(events);

    report(0.8, 0.3);

    EXPECT_THAT(events, IsEmpty());
}

TEST_F(SessionOverloadTests, ReportOfAnUnknownLimitIsIgnored)
{
    std::vector<Event> events;
    const auto subscription = record(events);
    simulator.overloads = {{.limit = simulator.limits.size(), .time = 0.7, .value = 0.3}};

    session->advance();

    EXPECT_THAT(events, IsEmpty());
    EXPECT_THAT(session->overloads(), IsEmpty());
}

TEST_F(SessionOverloadTests, ListenerFindsTheOverloadOfItsEvent)
{
    std::vector<Overload> found;
    const auto subscription = session->subscribe([&](const Event&) { found = session->overloads(); });

    report(0.7, 0.3);

    EXPECT_THAT(found, ElementsAre(overloadOf(0.3, 0.7)));
}

TEST_F(SessionOverloadTests, OverloadsStayAfterAStop)
{
    report(0.7, 0.3);

    ASSERT_TRUE(accepts(StopSimulation{}));

    EXPECT_THAT(session->overloads(), ElementsAre(overloadOf(0.3, 0.7)));
}

TEST_F(SessionOverloadTests, DeletedComponentHasNoOverloads)
{
    report(0.7, 0.3);
    ASSERT_EQ(session->overloads().size(), 1U);
    ASSERT_TRUE(accepts(StopSimulation{}));

    ASSERT_TRUE(accepts(DeleteElements{.element_ids = {uuid(added)}}));

    EXPECT_THAT(session->overloads(), IsEmpty());
}

TEST_F(SessionOverloadTests, NewRunHasNoOverloads)
{
    report(0.7, 0.3);
    ASSERT_EQ(session->overloads().size(), 1U);
    ASSERT_TRUE(accepts(StopSimulation{}));

    ASSERT_TRUE(accepts(StartSimulation{}));

    EXPECT_THAT(session->overloads(), IsEmpty());
}

}

}
