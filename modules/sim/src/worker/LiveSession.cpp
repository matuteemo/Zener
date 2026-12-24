#include "LiveSession.hpp"

#include <unistd.h>

#include <chrono>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <thread>
#include <utility>
#include <variant>

namespace zener::sim_worker {

using namespace sim::ipc;

LiveSession::LiveSession(ShmRingBuffer samples, ControlChannel channel, Terminate terminateProcess)
    : ring(std::move(samples)), control(std::move(channel)), terminate(std::move(terminateProcess))
{
}

Start LiveSession::receiveStart()
{
    try {
        auto message = control.receive();
        auto* request = std::get_if<Start>(&message);
        if (request == nullptr) {
            fail("the first control message must be 'start'");
        }
        return std::move(*request);
    } catch (const std::exception& error) {
        fail(error.what());
    }
}

Start LiveSession::start()
{
    auto accepted = receiveStart();
    publishState(RunState::Running);
    std::thread(&LiveSession::listen, this).detach();
    return accepted;
}

void LiveSession::refuse(const std::string& reason)
{
    receiveStart();
    fail(reason);
}

void LiveSession::publishChannels(const ChannelTable& table)
{
    try {
        send(table);
    } catch (const std::exception& error) {
        fail(error.what());
    }
}

void LiveSession::publishOverload(const Overload& overload)
{
    try {
        send(overload);
    } catch (const std::exception& error) {
        fail(error.what());
    }
}

void LiveSession::publishSample(const StreamSample& sample) noexcept
{
    ring.push(sample);
}

std::vector<SetInput> LiveSession::awaitInputs(double simTimeSeconds)
{
    std::unique_lock lock(commands);
    pace(simTimeSeconds, lock);
    if (paused) {
        publishState(RunState::Paused);
        resumed.wait(lock, [this] { return !paused; });
        pacer.restart(simTimeSeconds, WallClockPacer::Clock::now());
        limiter = {};
        publishState(RunState::Running);
    }
    return std::exchange(pendingInputs, {});
}

std::optional<SetFullChannels> LiveSession::takeFullChannels()
{
    const std::lock_guard lock(commands);
    return std::exchange(pendingFullChannels, std::nullopt);
}

void LiveSession::pace(double simTimeSeconds, std::unique_lock<std::mutex>& lock)
{
    const auto now = WallClockPacer::Clock::now();
    if (!std::exchange(pacing, true)) {
        pacer.restart(simTimeSeconds, now);
    }
    const auto due = pacer.advance(simTimeSeconds, now);
    limiter.update(pacer.lag());
    publishState(RunState::Running, pacer.percentRealTime());
    if (due - now >= WallClockPacer::shortestWait) {
        resumed.wait_until(lock, due, [this] { return paused; });
    }
}

void LiveSession::reportError(const std::string& reason)
{
    std::cerr << "zener-spice-worker: " << reason << '\n';
    try {
        send(Error{reason});
    } catch (const std::exception& error) {
        std::cerr << "zener-spice-worker: " << error.what() << '\n';
    }
}

void LiveSession::finish()
{
    publishState(RunState::Idle);
    for (;;) {
        ::pause();
    }
}

void LiveSession::fail(const std::string& reason)
{
    reportError(reason);
    publishState(RunState::Error);
    exitProcess(EXIT_FAILURE);
}

void LiveSession::listen()
{
    try {
        for (;;) {
            handle(control.receive());
        }
    } catch (const std::exception& error) {
        fail(error.what());
    }
}

void LiveSession::handle(const ControlMessage& message)
{
    if (std::holds_alternative<Pause>(message)) {
        setPaused(true);
    } else if (std::holds_alternative<Resume>(message)) {
        setPaused(false);
    } else if (std::holds_alternative<Stop>(message)) {
        exitProcess(EXIT_SUCCESS);
    } else if (const auto* input = std::get_if<SetInput>(&message)) {
        const std::lock_guard lock(commands);
        pendingInputs.push_back(*input);
    } else if (const auto* full = std::get_if<SetFullChannels>(&message)) {
        const std::lock_guard lock(commands);
        pendingFullChannels = *full;
    } else {
        fail("unexpected control message");
    }
}

void LiveSession::setPaused(bool value)
{
    {
        const std::lock_guard lock(commands);
        paused = value;
    }
    resumed.notify_one();
}

void LiveSession::send(const ControlMessage& message)
{
    const std::lock_guard lock(sending);
    control.send(message);
}

void LiveSession::publishState(RunState state, double percentRealTime) noexcept
{
    const std::lock_guard lock(publishing);
    if (failed) {
        return;
    }
    failed = state == RunState::Error;
    ring.publishStatus({percentRealTime, state, 0U});
}

void LiveSession::exitProcess(int exitCode)
{
    terminate(exitCode);
    std::_Exit(exitCode);
}

}
