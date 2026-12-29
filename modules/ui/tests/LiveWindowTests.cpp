#include "MainWindowFixture.hpp"

#include <zener/library/ComponentLibrary.hpp>
#include <zener/session/FileProjectStore.hpp>
#include <zener/session/Session.hpp>
#include <zener/sim/SpiceSimulator.hpp>

#include <QEventLoop>

#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>

namespace {

using namespace std::chrono_literals;

using zener::contracts::Point;
using zener::ui::samples::MainWindowFixture;

constexpr double ledCurrent = 12.75e-3;
constexpr double darkCurrent = 0.1e-3;
constexpr Point switchBody{.x = 5080000, .y = -5080000};

class LiveWindowTests : public MainWindowFixture {
protected:
    void SetUp() override
    {
        std::ifstream file(ZENER_SAMPLE_CIRCUIT_PATH);
        ASSERT_TRUE(file.is_open()) << "the sample circuit is missing";
        const std::string text{std::istreambuf_iterator<char>(file), {}};
        for (const auto& command : zener::contracts::readCommands(text)) {
            const auto result = session.execute(command);
            ASSERT_TRUE(result.ok()) << result.message;
        }
        ASSERT_NO_FATAL_FAILURE(open(session));
    }

    void TearDown() override { window.reset(); }

    static bool processEventsUntil(const std::function<bool()>& done)
    {
        const auto deadline = std::chrono::steady_clock::now() + 10s;
        while (std::chrono::steady_clock::now() < deadline) {
            QCoreApplication::processEvents(QEventLoop::WaitForMoreEvents, 20);
            if (done()) {
                return true;
            }
        }
        return false;
    }

    double latestCurrent() const { return plot->samples().empty() ? NAN : plot->samples().back().value; }

    const zener::library::ComponentLibrary library{ZENER_LIBRARY_DIR};
    zener::sim::SpiceSimulator simulator{ZENER_SPICE_WORKER_PATH};
    zener::session::FileProjectStore store;
    zener::session::Session session{library, simulator, store};
};

TEST_F(LiveWindowTests, ClosingTheSwitchRaisesThePlottedLedCurrent)
{
    ASSERT_NO_FATAL_FAILURE(choose("I(D1)"));
    trigger("Play");
    const bool dark = processEventsUntil([&] { return std::abs(latestCurrent()) < darkCurrent; });

    click(switchBody);
    const bool lit = processEventsUntil([&] { return std::abs(latestCurrent() - ledCurrent) < ledCurrent * 0.01; });

    EXPECT_TRUE(dark) << latestCurrent() << window->errorText().toStdString();
    EXPECT_TRUE(lit) << latestCurrent() << window->errorText().toStdString();
    EXPECT_EQ(window->stateText(), "Running");
}

}
