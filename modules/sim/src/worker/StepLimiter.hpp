#pragma once

#include "WallClockPacer.hpp"

#include <algorithm>
#include <chrono>

namespace zener::sim_worker {

class StepLimiter {
public:
    static constexpr double shortestSeconds{20e-6};
    static constexpr double longestSeconds{100e-6};

    void update(WallClockPacer::Clock::duration lag) noexcept
    {
        if (lag > WallClockPacer::recoverableLag) {
            saturated = true;
        } else if (lag < WallClockPacer::Clock::duration::zero()) {
            saturated = false;
        }
        limit = saturated ? longestSeconds : limitFor(lag);
    }

    double limitSeconds() const noexcept { return limit; }

private:
    static constexpr std::chrono::duration<double> toleratedLag{1e-3};
    static constexpr std::chrono::duration<double> longestStepLag{10e-3};

    static double limitFor(std::chrono::duration<double> lag) noexcept
    {
        const double load = std::clamp((lag - toleratedLag) / (longestStepLag - toleratedLag), 0.0, 1.0);
        return shortestSeconds + (longestSeconds - shortestSeconds) * load;
    }

    double limit{shortestSeconds};
    bool saturated{false};
};

}
