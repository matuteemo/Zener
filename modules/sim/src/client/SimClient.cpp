#include <zener/sim/SimClient.hpp>

#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <system_error>
#include <thread>
#include <utility>
#include <variant>

namespace zener::sim {

namespace {

using namespace std::chrono_literals;

constexpr auto shutdownPatience = 1000ms;
constexpr timeval sendTimeout{2, 0};

[[noreturn]] void failSystemCall(int error, const std::string& what)
{
    throw std::system_error(error, std::generic_category(), what);
}

class SharedMemory {
public:
    SharedMemory() : descriptor(memfd_create("zener-sim", MFD_CLOEXEC | MFD_ALLOW_SEALING))
    {
        if (descriptor < 0) {
            failSystemCall(errno, "cannot create the shared memory");
        }
    }

    SharedMemory(const SharedMemory&) = delete;
    SharedMemory& operator=(const SharedMemory&) = delete;

    ~SharedMemory() { close(descriptor); }

    int fd() const noexcept { return descriptor; }

    void sealSize() const
    {
        if (fcntl(descriptor, F_ADD_SEALS, F_SEAL_SHRINK | F_SEAL_GROW | F_SEAL_SEAL) != 0) {
            failSystemCall(errno, "cannot seal the shared memory");
        }
    }

private:
    int descriptor;
};

pid_t spawnWorker(const std::filesystem::path& executable, int sharedMemory, int control)
{
    std::array<std::string, 4> arguments{executable.string(), "--ipc", std::to_string(sharedMemory),
                                         std::to_string(control)};
    std::array<char*, 5> argv{};
    for (std::size_t index = 0; index < arguments.size(); ++index) {
        argv[index] = arguments[index].data();
    }

    posix_spawn_file_actions_t inherited;
    posix_spawn_file_actions_init(&inherited);
    posix_spawn_file_actions_adddup2(&inherited, sharedMemory, sharedMemory);
    posix_spawn_file_actions_adddup2(&inherited, control, control);
    pid_t pid = 0;
    const int error = posix_spawn(&pid, argv.front(), &inherited, nullptr, argv.data(), environ);
    posix_spawn_file_actions_destroy(&inherited);
    if (error != 0) {
        failSystemCall(error, "cannot launch " + executable.string());
    }
    return pid;
}

std::string describeExit(int status)
{
    return WIFSIGNALED(status) ? "the worker was killed by signal " + std::to_string(WTERMSIG(status))
                               : "the worker exited with code " + std::to_string(WEXITSTATUS(status));
}

}

SimClient::Worker SimClient::launch(const std::filesystem::path& executable, std::size_t ringCapacity)
{
    const SharedMemory memory;
    auto ring = ipc::ShmRingBuffer::create(memory.fd(), ringCapacity);
    memory.sealSize();
    ring.publishStatus({0.0, ipc::RunState::Running, 0U});
    auto [clientEnd, workerEnd] = ipc::ControlChannel::createPair();
    if (setsockopt(clientEnd.fd(), SOL_SOCKET, SO_SNDTIMEO, &sendTimeout, sizeof(sendTimeout)) != 0) {
        failSystemCall(errno, "cannot limit the control channel send time");
    }
    const pid_t pid = spawnWorker(executable, memory.fd(), workerEnd.fd());
    return {std::move(ring), std::move(clientEnd), pid};
}

SimClient::SimClient(Worker launched) : worker(std::move(launched)) {}

SimClient::SimClient(const std::filesystem::path& executable, std::vector<std::string> netlist,
                     std::size_t ringCapacity, std::vector<std::string> selectedChannels, ipc::Mode mode,
                     Streaming streaming, std::vector<ipc::Limit> limits)
    : SimClient(launch(executable, ringCapacity))
{
    send(ipc::Start{std::move(netlist), std::move(selectedChannels), mode, streaming.reducedInterval,
                    std::move(streaming.fullChannels), std::move(limits)});
}

SimClient::~SimClient()
{
    worker.control = ipc::ControlChannel{-1};
    if (!waitForExit(shutdownPatience)) {
        kill();
    }
}

void SimClient::pause()
{
    send(ipc::Pause{});
}

void SimClient::resume()
{
    send(ipc::Resume{});
}

void SimClient::setInput(std::string_view source, double value)
{
    send(ipc::SetInput{std::string(source), value});
}

void SimClient::setFullChannels(std::vector<std::string> channels)
{
    send(ipc::SetFullChannels{std::move(channels)});
}

std::optional<int> SimClient::stop(std::chrono::milliseconds patience)
{
    stopping = true;
    send(ipc::Stop{});
    if (!waitForExit(patience)) {
        kill();
    }
    receiveMessages();
    recordExit();
    return WIFEXITED(waitStatus) ? std::optional(WEXITSTATUS(waitStatus)) : std::nullopt;
}

std::vector<ipc::StreamSample> SimClient::poll()
{
    reap();
    if (const auto status = worker.ring.readStatus(); status && !reaped && !abandoned) {
        currentState = status->state;
        currentSpeed = status->percentRealTime;
    }
    std::vector<ipc::StreamSample> samples;
    for (std::size_t slot = 0; slot < worker.ring.capacity(); ++slot) {
        const auto sample = worker.ring.pop();
        if (!sample) {
            break;
        }
        if (ipc::isValid(*sample)) {
            samples.push_back(*sample);
        }
    }
    receiveMessages();
    if (reaped) {
        recordExit();
    }
    return samples;
}

std::vector<ipc::Overload> SimClient::takeOverloads()
{
    return std::exchange(overloads, {});
}

ipc::RunState SimClient::state() const noexcept
{
    return currentState;
}

double SimClient::percentRealTime() const noexcept
{
    return currentSpeed;
}

std::uint64_t SimClient::droppedCount() const noexcept
{
    return worker.ring.droppedCount();
}

const std::vector<ipc::Channel>& SimClient::channels() const noexcept
{
    return channelTable;
}

const std::string& SimClient::lastError() const noexcept
{
    return errorText;
}

pid_t SimClient::workerPid() const noexcept
{
    return worker.pid;
}

void SimClient::send(const ipc::ControlMessage& message)
{
    if (reaped || abandoned) {
        return;
    }
    try {
        worker.control.send(message);
    } catch (const ipc::ControlChannelError& error) {
        abandon(error.what());
    }
}

void SimClient::receiveMessages()
{
    try {
        while (auto message = worker.control.tryReceive()) {
            if (auto* table = std::get_if<ipc::ChannelTable>(&*message)) {
                channelTable = std::move(table->channels);
            } else if (const auto* overload = std::get_if<ipc::Overload>(&*message)) {
                overloads.push_back(*overload);
            } else if (auto* error = std::get_if<ipc::Error>(&*message)) {
                errorText = std::move(error->message);
            } else {
                throw ipc::InvalidMessage("unexpected control message from the worker");
            }
        }
    } catch (const std::runtime_error& error) {
        if (!reaped) {
            abandon(error.what());
        }
    }
}

void SimClient::abandon(const std::string& reason)
{
    if (errorText.empty()) {
        errorText = reason;
    }
    abandoned = true;
    currentSpeed = 0.0;
    currentState = ipc::RunState::Error;
    ::kill(worker.pid, SIGKILL);
}

void SimClient::reap()
{
    if (!reaped) {
        reaped = waitpid(worker.pid, &waitStatus, WNOHANG) == worker.pid;
    }
}

bool SimClient::waitForExit(std::chrono::milliseconds patience)
{
    const auto deadline = std::chrono::steady_clock::now() + patience;
    reap();
    while (!reaped && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(1ms);
        reap();
    }
    return reaped;
}

void SimClient::kill()
{
    ::kill(worker.pid, SIGKILL);
    while (waitpid(worker.pid, &waitStatus, 0) < 0 && errno == EINTR) {
    }
    reaped = true;
}

void SimClient::recordExit()
{
    currentSpeed = 0.0;
    if (stopping && WIFEXITED(waitStatus) && WEXITSTATUS(waitStatus) == 0) {
        currentState = ipc::RunState::Idle;
        return;
    }
    currentState = ipc::RunState::Error;
    if (errorText.empty() || (WIFSIGNALED(waitStatus) && !abandoned)) {
        errorText = describeExit(waitStatus);
    }
}

}
