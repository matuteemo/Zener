#include <zener/instruments/SpectrumPace.hpp>

#include <algorithm>

namespace zener::instruments {

namespace {

constexpr SpectrumPace::Clock::duration shortestInterval = std::chrono::milliseconds{100};
constexpr int restRatio = 4;

}

bool SpectrumPace::mayStart(Clock::time_point now) const
{
    return now >= nextStart;
}

void SpectrumPace::recordRound(Clock::time_point start, Clock::duration duration)
{
    nextStart = start + std::max(shortestInterval, restRatio * duration);
}

}
