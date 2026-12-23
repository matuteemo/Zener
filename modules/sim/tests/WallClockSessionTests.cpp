#include "LiveSession.hpp"

#include <zener/sim/ipc/ControlChannel.hpp>
#include <zener/sim/ipc/ShmRingBuffer.hpp>

#include <gtest/gtest.h>

#include <sys/mman.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <optional>
#include <thread>
#include <utility>

namespace {

using namespace std::chrono_literals;

using zener::sim::ipc::ControlChannel;
using zener::sim::ipc::Pause;
using zener::sim::ipc::Resume;
using zener::sim::ipc::RunState;
using zener::sim::ipc::RunStatus;
using zener::sim::ipc::ShmRingBuffer;
using zener::sim::ipc::Start;
using zener::sim::ipc::Stop;
using zener::sim_worker::LiveSession;
using zener::sim_worker::StepLimiter;

using Clock = std::chrono::steady_clock;

constexpr auto patience = 10s;
constexpr auto timeToStartWaiting = 50ms;
constexpr auto timeToSaturate = 100ms;
constexpr double stepBeyondPatienceSeconds = 60.0;

double secondsSince(Clock::time_point start)
{
    return std::chrono::duration<double>(Clock::now() - start).count();
}

class WallClockSessionTests : public ::testing::Test {
protected:
    void SetUp() override
    {
        const int memory = memfd_create("zener-pacing-test", MFD_CLOEXEC);
        ASSERT_GE(memory, 0);
        ring.emplace(ShmRingBuffer::create(memory, 16));
        auto [clientEnd, workerEnd] = ControlChannel::createPair();
        client.emplace(std::move(clientEnd));
        live = std::make_unique<LiveSession>(ShmRingBuffer::attach(memory), std::move(workerEnd),
                                             [promise = exitPromise](int code) {
                                                 const auto kept = promise;
                                                 kept->set_value(code);
                                                 for (;;) {
                                                     ::pause();
                                                 }
                                             });
        close(memory);
        client->send(Start{{"Pacing without ngspice"}});
        live->start();
        live->awaitInputs(0.0);
    }

    void TearDown() override
    {
        if (exitCode.valid()) {
            client->send(Stop{});
            EXPECT_EQ(exitCode.wait_for(patience), std::future_status::ready);
        }
    }

    RunStatus status() const { return ring->readStatus().value_or(RunStatus{}); }

    bool awaitState(RunState state) const
    {
        const auto deadline = Clock::now() + patience;
        while (status().state != state && Clock::now() < deadline) {
            std::this_thread::sleep_for(1ms);
        }
        return status().state == state;
    }

    bool pauseWhileWaitingFor(double simTimeSeconds)
    {
        waiting = std::jthread([this, simTimeSeconds] { live->awaitInputs(simTimeSeconds); });
        std::this_thread::sleep_for(timeToStartWaiting);
        client->send(Pause{});
        return awaitState(RunState::Paused);
    }

    void resumeAndJoin()
    {
        client->send(Resume{});
        waiting.join();
    }

    std::shared_ptr<std::promise<int>> exitPromise{std::make_shared<std::promise<int>>()};
    std::future<int> exitCode{exitPromise->get_future()};
    std::optional<ShmRingBuffer> ring;
    std::optional<ControlChannel> client;
    std::unique_ptr<LiveSession> live;
    std::jthread waiting;
};

TEST_F(WallClockSessionTests, AwaitInputsWaitsForTheWallClock)
{
    const auto start = Clock::now();

    live->awaitInputs(0.2);

    EXPECT_GE(secondsSince(start), 0.15);
}

TEST_F(WallClockSessionTests, AwaitInputsPublishesTheSpeed)
{
    for (int step = 1; step <= 100; ++step) {
        live->awaitInputs(step * 0.01);
    }

    EXPECT_GT(status().percentRealTime, 0.0);
    EXPECT_EQ(status().state, RunState::Running);
}

TEST_F(WallClockSessionTests, PauseInterruptsPacing)
{
    const bool paused = pauseWhileWaitingFor(stepBeyondPatienceSeconds);
    resumeAndJoin();

    EXPECT_TRUE(paused);
}

TEST_F(WallClockSessionTests, PauseReportsZeroSpeed)
{
    for (int step = 1; step <= 100; ++step) {
        live->awaitInputs(step * 0.01);
    }
    const double runningSpeed = status().percentRealTime;

    const bool paused = pauseWhileWaitingFor(stepBeyondPatienceSeconds);
    const double pausedSpeed = status().percentRealTime;
    resumeAndJoin();

    EXPECT_TRUE(paused);
    EXPECT_GT(runningSpeed, 0.0);
    EXPECT_DOUBLE_EQ(pausedSpeed, 0.0);
}

TEST_F(WallClockSessionTests, SpeedIsZeroUntilTheFirstWindowAfterAStart)
{
    live->awaitInputs(0.1);

    EXPECT_EQ(status().state, RunState::Running);
    EXPECT_DOUBLE_EQ(status().percentRealTime, 0.0);
}

TEST_F(WallClockSessionTests, SpeedIsZeroUntilTheFirstWindowAfterAResume)
{
    for (int step = 1; step <= 100; ++step) {
        live->awaitInputs(step * 0.01);
    }
    const double runningSpeed = status().percentRealTime;
    const bool paused = pauseWhileWaitingFor(stepBeyondPatienceSeconds);
    resumeAndJoin();

    live->awaitInputs(stepBeyondPatienceSeconds + 0.1);

    EXPECT_TRUE(paused);
    EXPECT_GT(runningSpeed, 0.0);
    EXPECT_EQ(status().state, RunState::Running);
    EXPECT_DOUBLE_EQ(status().percentRealTime, 0.0);
}

TEST_F(WallClockSessionTests, ResumeKeepsPacingFromThePausedTime)
{
    const bool paused = pauseWhileWaitingFor(stepBeyondPatienceSeconds);
    resumeAndJoin();
    const auto resumed = Clock::now();

    live->awaitInputs(stepBeyondPatienceSeconds + 0.2);

    EXPECT_TRUE(paused);
    EXPECT_GE(secondsSince(resumed), 0.15);
    EXPECT_LT(secondsSince(resumed), std::chrono::duration<double>(patience).count());
}

TEST_F(WallClockSessionTests, ResumeStartsAgainFromTheShortestStep)
{
    std::this_thread::sleep_for(timeToSaturate);
    live->awaitInputs(0.001);
    const double saturatedLimit = live->stepLimitSeconds();
    client->send(Pause{});
    std::this_thread::sleep_for(timeToSaturate);
    waiting = std::jthread([this] { live->awaitInputs(0.002); });
    const bool paused = awaitState(RunState::Paused);

    resumeAndJoin();

    EXPECT_TRUE(paused);
    EXPECT_DOUBLE_EQ(saturatedLimit, StepLimiter::longestSeconds);
    EXPECT_DOUBLE_EQ(live->stepLimitSeconds(), StepLimiter::shortestSeconds);
}

TEST_F(WallClockSessionTests, StopInterruptsPacing)
{
    std::atomic<bool> stepFinished{false};
    waiting = std::jthread([this, &stepFinished] {
        live->awaitInputs(2.0);
        stepFinished = true;
    });
    std::this_thread::sleep_for(timeToStartWaiting);

    client->send(Stop{});
    const int code = exitCode.get();
    const bool finishedBeforeExit = stepFinished;
    waiting.join();

    EXPECT_EQ(code, 0);
    EXPECT_FALSE(finishedBeforeExit);
}

}
