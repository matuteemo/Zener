#include <zener/instruments/SpectrumPace.hpp>

#include <gtest/gtest.h>

#include <chrono>

namespace {

using namespace std::chrono_literals;

using zener::instruments::SpectrumPace;

const SpectrumPace::Clock::time_point start{1h};

TEST(SpectrumPaceTests, FirstRoundStartsAtOnce)
{
    const SpectrumPace pace;

    EXPECT_TRUE(pace.mayStart(start));
}

TEST(SpectrumPaceTests, ShortRoundsStartTenTimesASecond)
{
    SpectrumPace pace;
    pace.recordRound(start, 3ms);

    EXPECT_FALSE(pace.mayStart(start + 99ms));
    EXPECT_TRUE(pace.mayStart(start + 100ms));
}

TEST(SpectrumPaceTests, LongRoundUsesAQuarterOfTheTime)
{
    SpectrumPace pace;
    pace.recordRound(start, 80ms);

    EXPECT_FALSE(pace.mayStart(start + 319ms));
    EXPECT_TRUE(pace.mayStart(start + 320ms));
}

TEST(SpectrumPaceTests, ShortRoundAfterALongOneRecoversTheRate)
{
    SpectrumPace pace;
    pace.recordRound(start, 80ms);
    pace.recordRound(start + 320ms, 3ms);

    EXPECT_TRUE(pace.mayStart(start + 420ms));
}

}
