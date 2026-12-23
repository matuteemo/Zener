#pragma once

#include <chrono>

namespace zener::sim_worker {

class WallClockPacer {
public:
    using Clock = std::chrono::steady_clock;

    static constexpr std::chrono::milliseconds recoverableLag{50};
    static constexpr std::chrono::milliseconds shortestWait{1};
    static constexpr std::chrono::milliseconds speedWindow{250};

    void restart(double simTimeSeconds, Clock::time_point now) noexcept
    {
        schedule = {simTimeSeconds, now};
        window = schedule;
        speedPercent = 0.0;
        currentLag = {};
    }

    Clock::time_point advance(double simTimeSeconds, Clock::time_point now) noexcept
    {
        measureSpeed(simTimeSeconds, now);
        const std::chrono::duration<double> simulated{simTimeSeconds - schedule.simTimeSeconds};
        const auto due = schedule.wallTime + std::chrono::duration_cast<Clock::duration>(simulated);
        currentLag = now - due;
        if (currentLag > recoverableLag) {
            schedule = {simTimeSeconds, now};
            return now;
        }
        return due;
    }

    Clock::duration lag() const noexcept { return currentLag; }

    double percentRealTime() const noexcept { return speedPercent; }

private:
    struct Mark {
        double simTimeSeconds{0.0};
        Clock::time_point wallTime{};
    };

    void measureSpeed(double simTimeSeconds, Clock::time_point now) noexcept
    {
        const std::chrono::duration<double> elapsed = now - window.wallTime;
        if (elapsed >= speedWindow) {
            speedPercent = 100.0 * (simTimeSeconds - window.simTimeSeconds) / elapsed.count();
            window = {simTimeSeconds, now};
        }
    }

    Mark schedule;
    Mark window;
    double speedPercent{0.0};
    Clock::duration currentLag{};
};

}
