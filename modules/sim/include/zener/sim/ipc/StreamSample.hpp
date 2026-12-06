#pragma once

#include <cstdint>

namespace zener::sim::ipc {

struct StreamSample {
    double simTimeSeconds{0.0};
    std::uint32_t channelId{0};
    std::uint32_t reserved{0};
    double value{0.0};
};

enum class RunState : std::uint32_t {
    Idle = 0,
    Running = 1,
    Paused = 2,
    Error = 3,
};

struct RunStatus {
    double percentRealTime{0.0};
    RunState state{RunState::Idle};
    std::uint32_t reserved{0};
};

bool isValid(const StreamSample& sample) noexcept;
bool isValid(const RunStatus& status) noexcept;

}
