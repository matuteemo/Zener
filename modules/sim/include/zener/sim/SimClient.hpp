#pragma once

#include <zener/sim/ipc/ControlChannel.hpp>
#include <zener/sim/ipc/ControlProtocol.hpp>
#include <zener/sim/ipc/ShmRingBuffer.hpp>
#include <zener/sim/ipc/StreamSample.hpp>

#include <sys/types.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace zener::sim {

inline constexpr std::size_t defaultRingCapacity = 262144;

struct Streaming {
    double reducedInterval{0.0};
    std::vector<std::string> fullChannels{};
};

class SimClient {
public:
    SimClient(const std::filesystem::path& worker, std::vector<std::string> netlist,
              std::size_t ringCapacity = defaultRingCapacity, std::vector<std::string> selectedChannels = {},
              ipc::Mode mode = ipc::Mode::Accurate, Streaming streaming = {},
              std::vector<ipc::Limit> limits = {});
    SimClient(const SimClient&) = delete;
    SimClient& operator=(const SimClient&) = delete;
    ~SimClient();

    void pause();
    void resume();
    void setInput(std::string_view source, double value);
    void setFullChannels(std::vector<std::string> channels);
    std::optional<int> stop(std::chrono::milliseconds patience);

    std::vector<ipc::StreamSample> poll();
    std::vector<ipc::Overload> takeOverloads();

    ipc::RunState state() const noexcept;
    double percentRealTime() const noexcept;
    std::uint64_t droppedCount() const noexcept;
    const std::vector<ipc::Channel>& channels() const noexcept;
    const std::string& lastError() const noexcept;
    pid_t workerPid() const noexcept;

private:
    struct Worker {
        ipc::ShmRingBuffer ring;
        ipc::ControlChannel control;
        pid_t pid;
    };

    static Worker launch(const std::filesystem::path& executable, std::size_t ringCapacity);

    explicit SimClient(Worker launched);

    void send(const ipc::ControlMessage& message);
    void receiveMessages();
    void abandon(const std::string& reason);
    void reap();
    bool waitForExit(std::chrono::milliseconds patience);
    void kill();
    void recordExit();

    Worker worker;
    std::vector<ipc::Channel> channelTable;
    std::vector<ipc::Overload> overloads;
    std::string errorText;
    ipc::RunState currentState{ipc::RunState::Running};
    double currentSpeed{0.0};
    int waitStatus{0};
    bool reaped{false};
    bool abandoned{false};
    bool stopping{false};
};

}
