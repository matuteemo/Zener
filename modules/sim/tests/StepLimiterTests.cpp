#include "StepLimiter.hpp"
#include "WallClockPacer.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <vector>

namespace {

using namespace std::chrono_literals;

using zener::sim_worker::StepLimiter;
using zener::sim_worker::WallClockPacer;

constexpr double tolerance = 1e-9;
constexpr auto sessionShortestWait = 1ms;

class SimulatedRun {
public:
    explicit SimulatedRun(std::chrono::microseconds waitThreshold = sessionShortestWait) : shortestWait(waitThreshold)
    {
        pacer.restart(0.0, now);
    }

    std::vector<double> run(int steps, std::chrono::microseconds costPerStep)
    {
        std::vector<double> limits;
        for (int step = 0; step < steps; ++step) {
            limits.push_back(limiter.limitSeconds());
            simTimeSeconds += limits.back();
            now += costPerStep;
            const auto due = pacer.advance(simTimeSeconds, now);
            if (due - now >= shortestWait) {
                now = std::max(now, due);
            }
            limiter.update(pacer.lag());
        }
        return limits;
    }

private:
    std::chrono::microseconds shortestWait;
    WallClockPacer pacer;
    StepLimiter limiter;
    WallClockPacer::Clock::time_point now{};
    double simTimeSeconds{0.0};
};

TEST(StepLimiterTests, LightLoadStaysAtTheShortestStep)
{
    SimulatedRun simulation;

    const auto limits = simulation.run(5000, 10us);

    EXPECT_NEAR(std::ranges::min(limits), StepLimiter::shortestSeconds, tolerance);
    EXPECT_NEAR(std::ranges::max(limits), StepLimiter::shortestSeconds, tolerance);
}

TEST(StepLimiterTests, SteadyLoadSettlesAtTheStepThatKeepsUp)
{
    SimulatedRun simulation;
    simulation.run(20000, 50us);

    const auto settled = simulation.run(5000, 50us);

    EXPECT_NEAR(std::ranges::min(settled), 50e-6, 1e-6);
    EXPECT_NEAR(std::ranges::max(settled), 50e-6, 1e-6);
}

TEST(StepLimiterTests, SaturatedLoadHoldsTheLongestStep)
{
    SimulatedRun simulation;
    simulation.run(5000, 250us);

    const auto saturated = simulation.run(5000, 250us);

    EXPECT_NEAR(std::ranges::min(saturated), StepLimiter::longestSeconds, tolerance);
    EXPECT_NEAR(std::ranges::max(saturated), StepLimiter::longestSeconds, tolerance);
}

TEST(StepLimiterTests, LimitReturnsToTheShortestStepWhenTheLoadEases)
{
    SimulatedRun simulation;
    const double loaded = simulation.run(5000, 250us).back();

    const double eased = simulation.run(5000, 10us).back();

    EXPECT_NEAR(loaded, StepLimiter::longestSeconds, tolerance);
    EXPECT_NEAR(eased, StepLimiter::shortestSeconds, tolerance);
}

TEST(StepLimiterTests, FluctuatingLoadHoldsTheLongestStepOnceSaturated)
{
    SimulatedRun simulation(sessionShortestWait);
    simulation.run(1000, 250us);
    std::vector<double> limits;

    for (int cycle = 0; cycle < 10000; ++cycle) {
        limits.push_back(simulation.run(1, 80us).back());
        limits.push_back(simulation.run(1, 130us).back());
    }

    EXPECT_NEAR(std::ranges::min(limits), StepLimiter::longestSeconds, tolerance);
}

}
