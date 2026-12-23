#include "WorkerProcess.hpp"

#include <zener/sim/SimClient.hpp>
#include <zener/sim/ipc/ControlChannel.hpp>
#include <zener/sim/ipc/ShmRingBuffer.hpp>

#include <gtest/gtest.h>

#include <fcntl.h>
#include <signal.h>
#include <sys/mman.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <functional>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

namespace {

namespace fs = std::filesystem;

using namespace std::chrono_literals;

using zener::sim::SimClient;
using zener::sim::ipc::ControlChannel;
using zener::sim::ipc::RunState;
using zener::sim::ipc::ShmRingBuffer;
using zener::sim::ipc::Start;
using zener::sim::ipc::StreamSample;
using zener::sim_worker::test::WorkerRun;

constexpr auto patience = 10s;

using Samples = std::vector<StreamSample>;

std::vector<std::string> dividerNetlist(const std::string& stopTime)
{
    return {"Live divider",  "VIN in 0 dc 0 external",      "R1 in out 1k",
            "R2 out 0 1k",   ".tran 10u " + stopTime + " 0 10u", ".end"};
}

std::vector<std::string> longNetlist()
{
    return dividerNetlist("100");
}

bool pollUntil(SimClient& client, const std::function<bool(const Samples&)>& done)
{
    const auto deadline = std::chrono::steady_clock::now() + patience;
    while (std::chrono::steady_clock::now() < deadline) {
        if (done(client.poll())) {
            return true;
        }
        std::this_thread::sleep_for(1ms);
    }
    return false;
}

bool awaitSamples(SimClient& client)
{
    return pollUntil(client, [](const Samples& samples) { return !samples.empty(); });
}

bool awaitState(SimClient& client, RunState state)
{
    return pollUntil(client, [&](const Samples&) { return client.state() == state; });
}

bool awaitError(SimClient& client)
{
    return pollUntil(client, [&](const Samples&) { return !client.lastError().empty(); });
}

bool awaitValue(SimClient& client, const std::string& channelName, double value)
{
    return pollUntil(client, [&](const Samples& samples) {
        const auto channel = std::ranges::find(client.channels(), channelName, &zener::sim::ipc::Channel::name);
        return channel != client.channels().end() && std::ranges::any_of(samples, [&](const StreamSample& sample) {
            return sample.channelId == channel->id && std::abs(sample.value - value) < 1e-6;
        });
    });
}

bool pauseAndDrain(SimClient& client)
{
    client.pause();
    const bool paused = awaitState(client, RunState::Paused);
    client.poll();
    return paused;
}

int openSharedMemoryOf(pid_t worker)
{
    std::error_code gone;
    for (const auto& entry : fs::directory_iterator("/proc/" + std::to_string(worker) + "/fd", gone)) {
        std::error_code unreadable;
        if (fs::read_symlink(entry.path(), unreadable).string().starts_with("/memfd:")) {
            return open(entry.path().c_str(), O_RDWR | O_CLOEXEC);
        }
    }
    return -1;
}

std::set<fs::path> entriesOf(const fs::path& directory)
{
    std::set<fs::path> entries;
    for (const auto& entry : fs::directory_iterator(directory)) {
        entries.insert(entry.path());
    }
    return entries;
}

std::set<fs::path> zenerSharedMemory()
{
    auto entries = entriesOf("/dev/shm");
    std::erase_if(entries, [](const fs::path& entry) { return !entry.filename().string().starts_with("zener"); });
    return entries;
}

TEST(SimIpcIntegrationTests, StartStreamsLiveSamples)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, longNetlist());

    const bool streamed = awaitValue(client, "out", 0.0);

    EXPECT_TRUE(streamed) << client.lastError();
    EXPECT_EQ(client.state(), RunState::Running);
}

TEST(SimIpcIntegrationTests, SetInputChangesTheWaveform)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, longNetlist());
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();

    client.setInput("VIN", 5.0);

    EXPECT_TRUE(awaitValue(client, "out", 2.5)) << client.lastError();
}

TEST(SimIpcIntegrationTests, PauseStopsSampleEmission)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, longNetlist());
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();

    ASSERT_TRUE(pauseAndDrain(client)) << client.lastError();
    std::this_thread::sleep_for(200ms);

    EXPECT_TRUE(client.poll().empty());
    EXPECT_EQ(client.state(), RunState::Paused);
}

TEST(SimIpcIntegrationTests, ResumeRestartsSampleEmission)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, longNetlist());
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();
    ASSERT_TRUE(pauseAndDrain(client)) << client.lastError();

    client.resume();

    EXPECT_TRUE(awaitSamples(client)) << client.lastError();
    EXPECT_TRUE(awaitState(client, RunState::Running));
}

TEST(SimIpcIntegrationTests, StopAfterAFullLifecycleExitsWithZero)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, longNetlist());
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();
    client.setInput("VIN", 5.0);
    ASSERT_TRUE(awaitValue(client, "out", 2.5)) << client.lastError();
    ASSERT_TRUE(pauseAndDrain(client)) << client.lastError();
    client.resume();
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();

    const std::optional<int> exitCode = client.stop(patience);

    EXPECT_EQ(exitCode, 0);
    EXPECT_EQ(client.state(), RunState::Idle);
}

TEST(SimIpcIntegrationTests, StopEndsAPausedWorker)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, longNetlist());
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();
    ASSERT_TRUE(pauseAndDrain(client)) << client.lastError();

    const std::optional<int> exitCode = client.stop(patience);

    EXPECT_EQ(exitCode, 0);
}

TEST(SimIpcIntegrationTests, FinishedRunStaysIdleUntilStop)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, dividerNetlist("10m"));
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();

    const bool idle = awaitState(client, RunState::Idle);
    const int alive = kill(client.workerPid(), 0);
    const std::optional<int> exitCode = client.stop(patience);

    EXPECT_TRUE(idle) << client.lastError();
    EXPECT_EQ(alive, 0);
    EXPECT_EQ(exitCode, 0);
}

TEST(SimIpcIntegrationTests, KilledWorkerLeavesTheClientInError)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, longNetlist());
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();
    ASSERT_GT(client.workerPid(), 0);

    kill(client.workerPid(), SIGKILL);

    EXPECT_TRUE(awaitState(client, RunState::Error));
    EXPECT_FALSE(client.lastError().empty());
}

TEST(SimIpcIntegrationTests, KilledWorkerReportsZeroSpeed)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, longNetlist());
    ASSERT_TRUE(pollUntil(client, [&](const auto&) { return client.percentRealTime() > 0.0; }))
        << client.lastError();

    kill(client.workerPid(), SIGKILL);

    EXPECT_TRUE(awaitState(client, RunState::Error));
    EXPECT_DOUBLE_EQ(client.percentRealTime(), 0.0);
}

TEST(SimIpcIntegrationTests, CommandsToAKilledWorkerAreHarmless)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, longNetlist());
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();
    ASSERT_GT(client.workerPid(), 0);

    kill(client.workerPid(), SIGKILL);

    EXPECT_NO_THROW(client.setInput("VIN", 1.0));
    EXPECT_NO_THROW(client.pause());
    EXPECT_NO_THROW(client.resume());
    EXPECT_EQ(client.stop(patience), std::nullopt);
    EXPECT_EQ(client.state(), RunState::Error);
}

TEST(SimIpcIntegrationTests, KilledWorkerLeaksNoSharedMemoryOrDescriptor)
{
    const auto sharedMemory = zenerSharedMemory();
    const auto descriptors = entriesOf("/proc/self/fd").size();
    {
        SimClient client(ZENER_SPICE_WORKER_PATH, longNetlist());
        ASSERT_TRUE(awaitSamples(client)) << client.lastError();
        ASSERT_GT(client.workerPid(), 0);

        kill(client.workerPid(), SIGKILL);
        ASSERT_TRUE(awaitState(client, RunState::Error));
    }

    EXPECT_EQ(zenerSharedMemory(), sharedMemory);
    EXPECT_EQ(entriesOf("/proc/self/fd").size(), descriptors);
}

TEST(SimIpcIntegrationTests, DestroyedClientLeavesNoWorker)
{
    pid_t worker = 0;
    {
        SimClient client(ZENER_SPICE_WORKER_PATH, longNetlist());
        ASSERT_TRUE(awaitSamples(client)) << client.lastError();
        worker = client.workerPid();
    }

    ASSERT_GT(worker, 0);
    EXPECT_EQ(kill(worker, 0), -1);
    EXPECT_EQ(errno, ESRCH);
}

TEST(SimIpcIntegrationTests, SharedMemoryCannotBeResized)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, longNetlist());
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();
    const int memory = openSharedMemoryOf(client.workerPid());
    ASSERT_GE(memory, 0);

    const int shrunk = ftruncate(memory, 0);
    const int grown = ftruncate(memory, off_t{1} << 30);
    const int seals = fcntl(memory, F_GET_SEALS);
    close(memory);

    EXPECT_EQ(shrunk, -1);
    EXPECT_EQ(grown, -1);
    EXPECT_EQ(seals, F_SEAL_SHRINK | F_SEAL_GROW | F_SEAL_SEAL);
}

TEST(SimIpcIntegrationTests, InvalidSamplesNeverReachTheConsumer)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, longNetlist());
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();
    ASSERT_TRUE(pauseAndDrain(client)) << client.lastError();
    const int memory = openSharedMemoryOf(client.workerPid());
    ASSERT_GE(memory, 0);
    ShmRingBuffer ring = ShmRingBuffer::attach(memory);
    close(memory);

    ring.push({1.0, 0U, 0U, std::numeric_limits<double>::quiet_NaN()});
    ring.push({std::numeric_limits<double>::infinity(), 0U, 0U, 1.0});
    ring.push({1.0, 0U, 0U, 42.0});
    const Samples samples = client.poll();

    ASSERT_EQ(samples.size(), 1U);
    EXPECT_DOUBLE_EQ(samples.front().value, 42.0);
}

TEST(SimIpcIntegrationTests, InvalidNetlistIsReportedAsAnError)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, {"Broken", "R1 in 0", ".tran 10u 1m", ".end"});

    const bool failed = awaitState(client, RunState::Error);

    EXPECT_TRUE(failed);
    EXPECT_FALSE(client.lastError().empty());
}

TEST(SimIpcIntegrationTests, UnknownInputReportsAnErrorAndTheRunContinues)
{
    SimClient client(ZENER_SPICE_WORKER_PATH, longNetlist());
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();

    client.setInput("VMISSING", 1.0);

    EXPECT_TRUE(awaitError(client));
    EXPECT_NE(client.lastError().find("VMISSING"), std::string::npos) << client.lastError();
    EXPECT_TRUE(awaitSamples(client));
    EXPECT_EQ(client.state(), RunState::Running);
}

TEST(SimIpcIntegrationTests, MissingWorkerExecutableThrows)
{
    const fs::path missing = "/nonexistent/zener-spice-worker";

    EXPECT_THROW(SimClient(missing, longNetlist()), std::system_error);
}

class SimIpcWorkerTests : public zener::sim_worker::test::WorkerProcessTest {};

TEST_F(SimIpcWorkerTests, WorkerExitsWhenItsClientDisappears)
{
    const int memory = memfd_create("zener-orphan-test", 0);
    const ShmRingBuffer ring = ShmRingBuffer::create(memory, 1024);
    auto channels = std::make_optional(ControlChannel::createPair());
    const int control = dup(channels->second.fd());
    channels->first.send(Start{longNetlist()});
    channels.reset();

    const WorkerRun run = launch({"--ipc", std::to_string(memory), std::to_string(control)});
    close(memory);
    close(control);

    EXPECT_TRUE(run.exited);
    EXPECT_EQ(run.exitCode, 1) << run.errors;
}

}
