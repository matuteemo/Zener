#include "InstrumentFixture.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <thread>
#include <vector>

namespace zener::session::samples {

namespace {

using namespace std::chrono_literals;

using contracts::StopSimulation;
using Clock = std::chrono::steady_clock;

class SessionSpectrumTests : public InstrumentSessionTests {
protected:
    void SetUp() override
    {
        ASSERT_NO_FATAL_FAILURE(InstrumentSessionTests::SetUp());
        ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    }

    void enable(int points)
    {
        ASSERT_TRUE(configure([points](auto& settings) {
                        settings.spectrum = {.enabled = true, .points = points, .oversampling = 4};
                    }).ok());
    }

    ChannelSpectra spectra() const
    {
        return session->oscilloscopeSpectra(uuid(oscilloscope)).value_or(ChannelSpectra{});
    }

    bool awaitSpectrum()
    {
        const auto deadline = Clock::now() + 10s;
        while (Clock::now() < deadline) {
            session->advance();
            if (spectra()[0]) {
                return true;
            }
            std::this_thread::sleep_for(1ms);
        }
        return false;
    }
};

TEST_F(SessionSpectrumTests, SpectrumArrivesWithAnEventOnTheCallingThread)
{
    std::vector<std::thread::id> threads;
    const auto subscription = session->subscribe([&threads](const Event& event) {
        if (event == Event::SpectrumReady) {
            threads.push_back(std::this_thread::get_id());
        }
    });
    ASSERT_NO_FATAL_FAILURE(enable(16384));
    deliver(firstChannel, sineSteps(1.0, 1000.0, 0.5));

    ASSERT_TRUE(awaitSpectrum());

    ASSERT_FALSE(threads.empty());
    EXPECT_EQ(threads.front(), std::this_thread::get_id());
    const auto spectrum = spectra()[0];
    ASSERT_TRUE(spectrum && spectrum->highestPeak);
    EXPECT_NEAR(spectrum->highestPeak->frequency, 1000.0, 1.0);
    EXPECT_NEAR(spectrum->highestPeak->amplitude, 1.0, 0.01);
}

TEST_F(SessionSpectrumTests, StoppedSimulationDiscardsTheSpectrumInProgress)
{
    ASSERT_NO_FATAL_FAILURE(enable(16384));
    deliver(firstChannel, sineSteps(1.0, 1000.0, 0.5));
    ASSERT_TRUE(awaitSpectrum());
    ASSERT_NO_FATAL_FAILURE(enable(262144));
    deliver(firstChannel, sineSteps(1.0, 1000.0, 5.5));

    ASSERT_TRUE(accepts(StopSimulation{}));
    const auto end = Clock::now() + 200ms;
    while (Clock::now() < end) {
        session->advance();
        EXPECT_FALSE(spectra()[0].has_value());
        std::this_thread::sleep_for(5ms);
    }
}

TEST_F(SessionSpectrumTests, OtherPointsDiscardThePreviousSpectrum)
{
    ASSERT_NO_FATAL_FAILURE(enable(16384));
    deliver(firstChannel, sineSteps(1.0, 1000.0, 0.5));
    ASSERT_TRUE(awaitSpectrum());

    ASSERT_NO_FATAL_FAILURE(enable(4096));
    const bool isKept = spectra()[0].has_value();

    EXPECT_FALSE(isKept);
    ASSERT_TRUE(awaitSpectrum());
    EXPECT_EQ(spectra()[0]->points, 4096U);
}

TEST_F(SessionSpectrumTests, ProbeMovedToAnotherNetDiscardsTheSpectrum)
{
    ASSERT_TRUE(accepts(contracts::PlaceProbe{.id = uuid(added), .reference = "TP1", .position = at(8, -2)}));
    ASSERT_TRUE(configure([](auto& settings) {
                    settings.channel_1.probe_id = uuid(added);
                    settings.spectrum = {.enabled = true, .points = 16384, .oversampling = 4};
                }).ok());
    deliver({.name = "1", .isCurrent = false}, sineSteps(1.0, 1000.0, 0.5));
    ASSERT_TRUE(awaitSpectrum());

    ASSERT_TRUE(accepts(contracts::MoveProbe{.probe_id = uuid(added), .position = at(0, -2)}));

    EXPECT_FALSE(spectra()[0].has_value());
}

TEST_F(SessionSpectrumTests, DisabledSpectrumIsNotComputed)
{
    ASSERT_NO_FATAL_FAILURE(enable(4096));
    deliver(firstChannel, sineSteps(1.0, 1000.0, 0.5));
    ASSERT_TRUE(awaitSpectrum());
    ASSERT_TRUE(configure([](auto&) {}).ok());

    const auto end = Clock::now() + 250ms;
    while (Clock::now() < end) {
        session->advance();
        std::this_thread::sleep_for(5ms);
    }

    EXPECT_FALSE(spectra()[0].has_value());
}

TEST_F(SessionSpectrumTests, SpectraAreRenewedAtMostTenTimesASecond)
{
    ASSERT_NO_FATAL_FAILURE(enable(4096));
    deliver(firstChannel, sineSteps(1.0, 1000.0, 0.5));
    ASSERT_TRUE(awaitSpectrum());
    int renewals = 0;
    const auto subscription =
        session->subscribe([&renewals](const Event& event) { renewals += event == Event::SpectrumReady ? 1 : 0; });

    const auto end = Clock::now() + 1s;
    double time = 0.5;
    while (Clock::now() < end) {
        deliver(firstChannel, {{.time = time, .value = 0.0}});
        time += 20e-6;
        std::this_thread::sleep_for(2ms);
    }

    EXPECT_GE(renewals, 2);
    EXPECT_LE(renewals, 11);
}

}

}
