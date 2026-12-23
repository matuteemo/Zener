#include "FakeSession.hpp"
#include "MainWindowFixture.hpp"

#include <QImage>
#include <QPainter>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <vector>

namespace {

using zener::contracts::SimulationState;
using zener::ui::samples::FakeSession;
using zener::ui::samples::MainWindowFixture;

constexpr std::size_t frames = 300;
constexpr std::size_t points = 500;
constexpr double limitMilliseconds = 4;

class WindowMeasurementTests : public MainWindowFixture {
protected:
    void SetUp() override { ASSERT_NO_FATAL_FAILURE(open(session)); }

    void TearDown() override { window.reset(); }

    void fillHistory(std::size_t frame)
    {
        auto& history = session.currents["D1"];
        history.clear();
        for (std::size_t point = 0; point < points; ++point) {
            const double time = 0.01 * static_cast<double>(frame + point);
            history.push_back({.time = time, .value = 12.75e-3 * std::sin(time)});
        }
    }

    template <typename Drawn>
    static void drawOnce(const Drawn& widget)
    {
        QImage target(widget.size(), QImage::Format_ARGB32_Premultiplied);
        QPainter painter(&target);
        widget.draw(painter);
    }

    ::testing::NiceMock<FakeSession> session;
};

double percentile99(std::vector<double> values)
{
    std::ranges::sort(values);
    return values.at(values.size() * 99 / 100);
}

TEST_F(WindowMeasurementTests, FrameWithAFullGraphStaysWithinItsLimit)
{
    session.changeTo(SimulationState::Running);
    ASSERT_NO_FATAL_FAILURE(choose("I(D1)"));
    std::vector<double> ticks;
    std::vector<double> drawings;

    for (std::size_t frame = 0; frame < frames; ++frame) {
        fillHistory(frame);
        const auto start = std::chrono::steady_clock::now();
        window->tick();
        const auto ticked = std::chrono::steady_clock::now();
        drawOnce(*plot);
        drawOnce(*canvas);
        const auto drawn = std::chrono::steady_clock::now();
        ticks.push_back(std::chrono::duration<double, std::milli>(ticked - start).count());
        drawings.push_back(std::chrono::duration<double, std::milli>(drawn - ticked).count());
    }

    std::cout << "p99 tick " << percentile99(ticks) << " ms, p99 drawing " << percentile99(drawings) << " ms\n";
    EXPECT_EQ(plot->samples().size(), points);
    EXPECT_LT(percentile99(ticks), limitMilliseconds);
}

}
