#include "InstrumentSignals.hpp"

#include <zener/instruments/Oscilloscope.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>

namespace {

using zener::contracts::OscilloscopeSettings;
using zener::instruments::ChannelView;
using zener::instruments::defaultOscilloscope;
using zener::instruments::Oscilloscope;
using zener::instruments::samples::constant;
using zener::instruments::samples::Signal;
using zener::instruments::samples::sine;
using zener::instruments::samples::standardStep;
using zener::instruments::samples::steps;

double highestColumn(const ChannelView& channel)
{
    double highest = -INFINITY;
    for (const auto& column : channel.columns) {
        highest = column ? std::max(highest, column->highest) : highest;
    }
    return highest;
}

std::ptrdiff_t filledColumns(const ChannelView& channel)
{
    return std::ranges::count_if(channel.columns, [](const auto& column) { return column.has_value(); });
}

double stepAtSixSeconds(double time)
{
    return time >= 6.0 ? 5.0 : 0.0;
}

class OscilloscopeViewTests : public ::testing::Test {
protected:
    void SetUp() override { oscilloscope.startRun(standardStep); }

    void feed(const Signal& signal, double from, double to) { oscilloscope.add(0, steps(signal, from, to)); }

    void setTrigger(const std::string& slope, double level, const std::string& mode = "automatic")
    {
        settings.trigger = {.channel = 1, .slope = slope, .level = level, .mode = mode};
        oscilloscope.configure(settings);
    }

    OscilloscopeSettings settings{defaultOscilloscope()};
    Oscilloscope oscilloscope{settings};
};

TEST_F(OscilloscopeViewTests, NarrowPulseKeepsItsHeight)
{
    settings.seconds_per_division = 0.5;
    oscilloscope.configure(settings);
    feed([](double time) { return time >= 2.0 && time < 2.0001 ? 5.0 : 0.0; }, 0.0, 5.2);

    const auto view = oscilloscope.view(500);

    EXPECT_EQ(view.channels[0].columns.size(), 500U);
    EXPECT_NEAR(highestColumn(view.channels[0]), 5.0, 0.01);
}

TEST_F(OscilloscopeViewTests, WindowHasTenDivisions)
{
    feed(sine(1.0, 1000.0), 0.0, 0.1);

    const auto view = oscilloscope.view(100);

    EXPECT_NEAR(view.end - view.start, 10e-3, 1e-6);
    EXPECT_NEAR(view.sampleRate, 50e3, 1.0);
}

TEST_F(OscilloscopeViewTests, MetricsUseTheWholeCyclesOfTheWindow)
{
    settings.seconds_per_division = 0.25e-3;
    oscilloscope.configure(settings);
    feed(sine(1.0, 1000.0), 0.0, 0.1);

    const auto view = oscilloscope.view(100);

    ASSERT_TRUE(view.channels[0].metrics.has_value());
    EXPECT_NEAR(view.channels[0].metrics->mean, 0.0, 0.01);
    EXPECT_NEAR(view.channels[0].metrics->rms, 0.7071, 0.0071);
    EXPECT_FALSE(view.channels[1].metrics.has_value());
}

TEST_F(OscilloscopeViewTests, TriggerIsAtTheCenterInDifferentMoments)
{
    const auto signal = sine(1.0, 130.0);
    feed(signal, 0.0, 0.1);
    const auto first = oscilloscope.view(100);
    feed(signal, 0.1, 0.1534);
    const auto second = oscilloscope.view(100);

    for (const auto& view : {first, second}) {
        ASSERT_TRUE(view.triggerTime.has_value());
        EXPECT_NEAR(*view.triggerTime, (view.start + view.end) / 2.0, 1e-6);
        EXPECT_NEAR(signal(*view.triggerTime), 0.0, 0.01);
        EXPECT_GT(signal(*view.triggerTime + 1e-4), 0.0);
    }
    EXPECT_GT(*second.triggerTime, *first.triggerTime);
}

TEST_F(OscilloscopeViewTests, TriggerIsTheLatestWithACompleteWindow)
{
    feed(sine(1.0, 1000.0), 0.0, 0.1);

    const auto view = oscilloscope.view(100);

    ASSERT_TRUE(view.triggerTime.has_value());
    EXPECT_LE(view.end, 0.1);
    EXPECT_GT(view.end, 0.1 - 1.1e-3);
}

TEST_F(OscilloscopeViewTests, FallingSlopeFallsThroughTheLevel)
{
    const auto signal = sine(1.0, 130.0);
    setTrigger("falling", 0.5);
    feed(signal, 0.0, 0.1);

    const auto view = oscilloscope.view(100);

    ASSERT_TRUE(view.triggerTime.has_value());
    EXPECT_NEAR(signal(*view.triggerTime), 0.5, 0.01);
    EXPECT_LT(signal(*view.triggerTime + 1e-4), 0.5);
}

TEST_F(OscilloscopeViewTests, SecondChannelCanBeTheTrigger)
{
    settings.trigger.channel = 2;
    settings.trigger.level = 2.0;
    oscilloscope.configure(settings);
    oscilloscope.add(0, steps(constant(0.0), 0.0, 0.1));
    oscilloscope.add(1, steps(sine(3.0, 130.0), 0.0, 0.1));

    const auto view = oscilloscope.view(100);

    ASSERT_TRUE(view.triggerTime.has_value());
    EXPECT_NEAR(sine(3.0, 130.0)(*view.triggerTime), 2.0, 0.02);
}

TEST_F(OscilloscopeViewTests, AutomaticModeWithoutACrossingShowsTheLatest)
{
    setTrigger("rising", 1.0);
    feed(constant(5.0), 0.0, 0.1);

    const auto view = oscilloscope.view(100);

    EXPECT_FALSE(view.triggerTime.has_value());
    EXPECT_NEAR(view.end, 0.1, 1e-4);
    EXPECT_NEAR(highestColumn(view.channels[0]), 5.0, 0.01);
}

TEST_F(OscilloscopeViewTests, NormalModeKeepsTheLastTriggeredWindow)
{
    setTrigger("rising", 0.0, "normal");
    feed(sine(1.0, 1000.0), 0.0, 0.1);
    const auto triggered = oscilloscope.view(100);
    feed(constant(5.0), 0.1, 7.0);

    const auto later = oscilloscope.view(100);

    ASSERT_TRUE(triggered.triggerTime.has_value());
    ASSERT_TRUE(later.triggerTime.has_value());
    EXPECT_LE(*later.triggerTime, 0.1001);
    EXPECT_GE(*later.triggerTime, *triggered.triggerTime);
    EXPECT_GT(highestColumn(later.channels[0]), 0.9);
}

TEST_F(OscilloscopeViewTests, RestartedTriggerChannelDropsTheHeldWindow)
{
    setTrigger("rising", 0.0, "normal");
    feed(sine(1.0, 1000.0), 0.0, 0.1);
    feed(constant(5.0), 0.1, 7.0);
    ASSERT_TRUE(oscilloscope.view(100).triggerTime.has_value());

    oscilloscope.restart(0);

    const auto view = oscilloscope.view(100);
    EXPECT_FALSE(view.triggerTime.has_value());
    EXPECT_EQ(filledColumns(view.channels[0]), 0);
}

TEST_F(OscilloscopeViewTests, RestartedOtherChannelKeepsTheHeldTriggerTrace)
{
    setTrigger("rising", 0.0, "normal");
    oscilloscope.add(1, steps(constant(2.0), 0.0, 0.1));
    feed(sine(1.0, 1000.0), 0.0, 0.1);
    feed(constant(5.0), 0.1, 7.0);
    ASSERT_GT(filledColumns(oscilloscope.view(100).channels[1]), 0);

    oscilloscope.restart(1);

    const auto view = oscilloscope.view(100);
    EXPECT_TRUE(view.triggerTime.has_value());
    EXPECT_GT(highestColumn(view.channels[0]), 0.9);
    EXPECT_EQ(filledColumns(view.channels[1]), 0);
}

TEST_F(OscilloscopeViewTests, ZoomOutOfAPausedEventShowsTheCapture)
{
    setTrigger("rising", 2.5, "normal");
    feed(stepAtSixSeconds, 0.0, 6.4);
    settings.seconds_per_division = 0.1;
    oscilloscope.configure(settings);

    const auto view = oscilloscope.view(100);

    ASSERT_TRUE(view.triggerTime.has_value());
    EXPECT_NEAR(*view.triggerTime, 6.0, 1e-4);
    EXPECT_GE(filledColumns(view.channels[0]), 89);
}

TEST_F(OscilloscopeViewTests, ZoomedEventStaysCompleteAfterLeavingTheCapture)
{
    setTrigger("rising", 2.5, "normal");
    feed(stepAtSixSeconds, 0.0, 6.6);
    settings.seconds_per_division = 0.1;
    oscilloscope.configure(settings);
    feed(stepAtSixSeconds, 6.6, 13.0);

    const auto view = oscilloscope.view(100);

    ASSERT_TRUE(view.triggerTime.has_value());
    EXPECT_NEAR(*view.triggerTime, 6.0, 1e-4);
    EXPECT_GE(filledColumns(view.channels[0]), 99);
}

TEST_F(OscilloscopeViewTests, DelayMovesTheWindow)
{
    feed(sine(1.0, 10.0), 0.0, 0.5);
    const auto centered = oscilloscope.view(100);
    settings.delay = -2e-3;
    oscilloscope.configure(settings);

    const auto moved = oscilloscope.view(100);

    ASSERT_TRUE(centered.triggerTime.has_value());
    ASSERT_TRUE(moved.triggerTime.has_value());
    EXPECT_NEAR((moved.start + moved.end) / 2.0 - *moved.triggerTime, -2e-3, 1e-6);
}

TEST_F(OscilloscopeViewTests, TimePerDivisionZoomsTheSameCapture)
{
    feed(sine(1.0, 1000.0), 0.0, 0.5);
    settings.seconds_per_division = 1e-2;
    oscilloscope.configure(settings);

    const auto view = oscilloscope.view(100);

    EXPECT_NEAR(view.end - view.start, 0.1, 1e-6);
    EXPECT_NEAR(highestColumn(view.channels[0]), 1.0, 0.01);
}

TEST_F(OscilloscopeViewTests, LossInsideTheWindowMakesItIncomplete)
{
    feed(sine(1.0, 1000.0), 0.0, 0.1);
    const auto before = oscilloscope.view(100);
    oscilloscope.markLoss();
    feed(sine(1.0, 1000.0), 0.101, 0.105);

    const auto after = oscilloscope.view(100);
    feed(sine(1.0, 1000.0), 0.105, 0.3);

    EXPECT_FALSE(before.isIncomplete);
    EXPECT_TRUE(after.isIncomplete);
    EXPECT_FALSE(oscilloscope.view(100).isIncomplete);
}

TEST_F(OscilloscopeViewTests, EmptyCaptureGivesAnEmptyView)
{
    const auto view = oscilloscope.view(100);

    EXPECT_EQ(view.channels[0].columns.size(), 100U);
    EXPECT_FALSE(view.channels[0].metrics.has_value());
    EXPECT_FALSE(view.triggerTime.has_value());
}

}
