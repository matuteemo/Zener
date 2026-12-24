#pragma once

#include "StepLimiter.hpp"
#include "WallClockPacer.hpp"

#include <zener/sim/ipc/ControlChannel.hpp>
#include <zener/sim/ipc/ShmRingBuffer.hpp>

#include <condition_variable>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace zener::sim_worker {

class LiveSession {
public:
    using Terminate = std::function<void(int)>;

    LiveSession(sim::ipc::ShmRingBuffer samples, sim::ipc::ControlChannel channel, Terminate terminateProcess);

    sim::ipc::Start start();
    [[noreturn]] void refuse(const std::string& reason);

    void publishChannels(const sim::ipc::ChannelTable& table);
    void publishOverload(const sim::ipc::Overload& overload);
    void publishSample(const sim::ipc::StreamSample& sample) noexcept;
    std::vector<sim::ipc::SetInput> awaitInputs(double simTimeSeconds);
    std::optional<sim::ipc::SetFullChannels> takeFullChannels();
    double stepLimitSeconds() const noexcept { return limiter.limitSeconds(); }
    void reportError(const std::string& reason);

    [[noreturn]] void finish();
    [[noreturn]] void fail(const std::string& reason);

private:
    sim::ipc::Start receiveStart();
    void listen();
    void handle(const sim::ipc::ControlMessage& message);
    void setPaused(bool value);
    void send(const sim::ipc::ControlMessage& message);
    void pace(double simTimeSeconds, std::unique_lock<std::mutex>& lock);
    void publishState(sim::ipc::RunState state, double percentRealTime = 0.0) noexcept;
    [[noreturn]] void exitProcess(int exitCode);

    sim::ipc::ShmRingBuffer ring;
    sim::ipc::ControlChannel control;
    Terminate terminate;
    std::mutex sending;
    std::mutex commands;
    std::mutex publishing;
    std::condition_variable resumed;
    std::vector<sim::ipc::SetInput> pendingInputs;
    std::optional<sim::ipc::SetFullChannels> pendingFullChannels;
    WallClockPacer pacer;
    StepLimiter limiter;
    bool pacing{false};
    bool paused{false};
    bool failed{false};
};

}
