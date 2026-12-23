#include "WallClockPacer.hpp"

#include <gtest/gtest.h>

#include <chrono>

namespace {

using namespace std::chrono_literals;

using zener::sim_worker::WallClockPacer;

using TimePoint = WallClockPacer::Clock::time_point;

constexpr double timeTolerance = 1e-6;
constexpr double percentTolerance = 1.0;

double secondsBetween(TimePoint from, TimePoint to)
{
    return std::chrono::duration<double>(to - from).count();
}

struct Progress {
    double simTimeSeconds{0.0};
    TimePoint now{};
};

Progress simulateSteps(WallClockPacer& pacer, Progress from, int steps, std::chrono::milliseconds wallPerStep)
{
    for (int step = 0; step < steps; ++step) {
        from.simTimeSeconds += 1e-3;
        from.now += wallPerStep;
        pacer.advance(from.simTimeSeconds, from.now);
    }
    return from;
}

TEST(WallClockPacerTests, AdvanceAheadOfTheClockIsDueAtItsSimulatedTime)
{
    const TimePoint start{};
    WallClockPacer pacer;
    pacer.restart(1.0, start);

    const TimePoint due = pacer.advance(1.02, start + 5ms);

    EXPECT_NEAR(secondsBetween(start, due), 0.02, timeTolerance);
}

TEST(WallClockPacerTests, AdvanceAfterAShortLagKeepsTheOriginalSchedule)
{
    const TimePoint start{};
    WallClockPacer pacer;
    pacer.restart(0.0, start);
    pacer.advance(0.02, start + 30ms);

    const TimePoint due = pacer.advance(0.04, start + 30ms);

    EXPECT_NEAR(secondsBetween(start, due), 0.04, timeTolerance);
}

TEST(WallClockPacerTests, AdvanceAfterALongLagDoesNotRecoverIt)
{
    const TimePoint start{};
    WallClockPacer pacer;
    pacer.restart(0.0, start);
    pacer.advance(0.02, start + 1s);

    const TimePoint due = pacer.advance(0.04, start + 1s);

    EXPECT_NEAR(secondsBetween(start, due), 1.02, timeTolerance);
}

TEST(WallClockPacerTests, LagIsNegativeAheadOfTheClock)
{
    const TimePoint start{};
    WallClockPacer pacer;
    pacer.restart(0.0, start);

    pacer.advance(0.02, start + 5ms);

    EXPECT_NEAR(std::chrono::duration<double>(pacer.lag()).count(), -0.015, timeTolerance);
}

TEST(WallClockPacerTests, LagKeepsTheDelayThatIsNotRecovered)
{
    const TimePoint start{};
    WallClockPacer pacer;
    pacer.restart(0.0, start);

    pacer.advance(0.02, start + 1s);

    EXPECT_NEAR(std::chrono::duration<double>(pacer.lag()).count(), 0.98, timeTolerance);
}

TEST(WallClockPacerTests, RestartMovesTheScheduleToTheNewOrigin)
{
    const TimePoint start{};
    WallClockPacer pacer;
    pacer.restart(0.0, start);
    pacer.restart(0.5, start + 10s);

    const TimePoint due = pacer.advance(0.52, start + 10s);

    EXPECT_NEAR(secondsBetween(start, due), 10.02, timeTolerance);
}

TEST(WallClockPacerTests, PercentRealTimeOnPaceIsOneHundred)
{
    WallClockPacer pacer;
    pacer.restart(0.0, TimePoint{});

    simulateSteps(pacer, {}, 1000, 1ms);

    EXPECT_NEAR(pacer.percentRealTime(), 100.0, percentTolerance);
}

TEST(WallClockPacerTests, PercentRealTimeAtHalfSpeedIsFifty)
{
    WallClockPacer pacer;
    pacer.restart(0.0, TimePoint{});

    simulateSteps(pacer, {}, 1000, 2ms);

    EXPECT_NEAR(pacer.percentRealTime(), 50.0, percentTolerance);
}

TEST(WallClockPacerTests, PercentRealTimeFollowsTheRecentSpeed)
{
    WallClockPacer pacer;
    pacer.restart(0.0, TimePoint{});
    const Progress slow = simulateSteps(pacer, {}, 1000, 4ms);

    simulateSteps(pacer, slow, 1000, 1ms);

    EXPECT_NEAR(pacer.percentRealTime(), 100.0, percentTolerance);
}

TEST(WallClockPacerTests, RestartClearsThePercentRealTime)
{
    WallClockPacer pacer;
    pacer.restart(0.0, TimePoint{});
    const Progress running = simulateSteps(pacer, {}, 1000, 1ms);
    const double speedBeforeRestart = pacer.percentRealTime();

    pacer.restart(running.simTimeSeconds, running.now);

    EXPECT_NEAR(speedBeforeRestart, 100.0, percentTolerance);
    EXPECT_DOUBLE_EQ(pacer.percentRealTime(), 0.0);
}

}
