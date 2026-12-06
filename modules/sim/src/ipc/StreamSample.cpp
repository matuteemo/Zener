#include <zener/sim/ipc/StreamSample.hpp>

#include <cmath>

namespace zener::sim::ipc {

namespace {

bool isKnownState(RunState state) noexcept
{
    return state >= RunState::Idle && state <= RunState::Error;
}

}

bool isValid(const StreamSample& sample) noexcept
{
    return std::isfinite(sample.simTimeSeconds) && std::isfinite(sample.value);
}

bool isValid(const RunStatus& status) noexcept
{
    return std::isfinite(status.percentRealTime) && status.percentRealTime >= 0.0 && isKnownState(status.state);
}

}
