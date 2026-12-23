#pragma once

#include <chrono>

namespace zener::instruments {

class SpectrumPace {
public:
    using Clock = std::chrono::steady_clock;

    bool mayStart(Clock::time_point now) const;
    void recordRound(Clock::time_point start, Clock::duration duration);

private:
    Clock::time_point nextStart{Clock::time_point::min()};
};

}
