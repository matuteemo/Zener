#include <zener/instruments/Settings.hpp>
#include <zener/library/ComponentLibrary.hpp>
#include <zener/session/Session.hpp>
#include <zener/sim/SpiceSimulator.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {

using namespace std::chrono_literals;

using zener::contracts::AddWire;
using zener::contracts::ChannelSource;
using zener::contracts::Command;
using zener::contracts::ConfigureMultimeter;
using zener::contracts::ConfigureOscilloscope;
using zener::contracts::MultimeterSettings;
using zener::contracts::OscilloscopeSettings;
using zener::contracts::PlaceComponent;
using zener::contracts::Point;
using zener::contracts::StartSimulation;
using zener::instruments::MultimeterReading;
using zener::instruments::OscilloscopeView;
using zener::instruments::ReadingState;
using zener::session::Session;

constexpr auto patience = 10s;
constexpr int source = 1;
constexpr int resistor = 3;
constexpr int oscilloscope = 4;
constexpr int multimeter = 5;

std::string uuid(int number)
{
    return "5b0c7f0e-3a52-4c55-9a0e-0d5a3f1f6a" + std::to_string(10 + number);
}

Point at(std::int64_t column, std::int64_t row)
{
    return {.x = column * 2540000, .y = row * 2540000};
}

PlaceComponent place(int number, std::string reference, std::string libraryId, Point position,
                     std::map<std::string, double> parameters = {})
{
    return {.id = uuid(number),
            .reference = std::move(reference),
            .library_id = std::move(libraryId),
            .position = position,
            .parameters = std::move(parameters)};
}

class LiveInstrumentTests : public ::testing::Test {
protected:
    void SetUp() override
    {
        const std::vector<Command> commands{
            place(source, "V1", "ac_source", at(0, 0), {{"amplitude", 1.0}, {"frequency", 1000.0}}),
            place(2, "GND1", "ground", at(0, 2)),
            place(resistor, "R1", "resistor", at(6, -2)),
            place(oscilloscope, "XSC1", "oscilloscope", at(11, 7)),
            place(multimeter, "XMM1", "multimeter", at(30, 10)),
            AddWire{.id = uuid(6), .points = {at(0, -2), at(4, -2)}},
            AddWire{.id = uuid(7), .points = {at(8, -2), at(8, 2), at(0, 2)}},
            AddWire{.id = uuid(8), .points = {at(4, -2), at(4, -4), at(-4, -4), at(-4, 6), at(8, 6)}}};
        for (const auto& command : commands) {
            const auto result = session.execute(command);
            ASSERT_TRUE(result.ok()) << result.code << ": " << result.message;
        }
    }

    bool configure(const std::function<void(OscilloscopeSettings&)>& change)
    {
        auto settings = zener::instruments::defaultOscilloscope();
        change(settings);
        return session.execute(ConfigureOscilloscope{.component_id = uuid(oscilloscope), .settings = settings}).ok();
    }

    bool configureMeter(const std::function<void(MultimeterSettings&)>& change)
    {
        auto settings = zener::instruments::defaultMultimeter();
        change(settings);
        return session.execute(ConfigureMultimeter{.component_id = uuid(multimeter), .settings = settings}).ok();
    }

    bool advanceUntil(const std::function<bool()>& isDone)
    {
        const auto deadline = std::chrono::steady_clock::now() + patience;
        while (std::chrono::steady_clock::now() < deadline) {
            session.advance();
            if (isDone()) {
                return true;
            }
            std::this_thread::sleep_for(5ms);
        }
        return false;
    }

    OscilloscopeView view() const
    {
        return session.oscilloscopeView(uuid(oscilloscope), 200).value_or(OscilloscopeView{});
    }

    MultimeterReading reading() const
    {
        return session.multimeterReading(uuid(multimeter)).value_or(MultimeterReading{});
    }

    bool awaitRms(std::size_t channel, double expected)
    {
        return advanceUntil([&] {
            const auto metrics = view().channels.at(channel).metrics;
            return metrics && metrics->frequency && std::abs(metrics->rms - expected) < expected * 0.01;
        });
    }

    const zener::library::ComponentLibrary library{ZENER_COMPONENTS_DIR};
    zener::sim::SpiceSimulator simulator{ZENER_SPICE_WORKER_PATH};
    Session session{library, simulator};
};

TEST_F(LiveInstrumentTests, WiredChannelMeasuresTheSine)
{
    ASSERT_TRUE(session.execute(StartSimulation{}).ok());

    ASSERT_TRUE(awaitRms(0, 0.7071));
    ASSERT_TRUE(advanceUntil([&] { return view().triggerTime.has_value(); }));

    const auto shown = view();
    EXPECT_NEAR(*shown.channels[0].metrics->frequency, 1000.0, 10.0);
    EXPECT_NEAR(shown.channels[0].metrics->peakToPeak, 2.0, 0.02);
    EXPECT_TRUE(shown.triggerTime.has_value());
}

TEST_F(LiveInstrumentTests, SourceIsChosenDuringTheRun)
{
    ASSERT_TRUE(session.execute(StartSimulation{}).ok());
    ASSERT_TRUE(awaitRms(0, 0.7071));
    const auto worker = simulator.workerPid();

    ASSERT_TRUE(configure([](auto& settings) {
        settings.channel_2.source = ChannelSource{.component_id = uuid(resistor)};
    }));

    EXPECT_TRUE(awaitRms(1, 0.7071e-3));
    EXPECT_EQ(simulator.workerPid(), worker);
}

TEST_F(LiveInstrumentTests, FastRateIsEffectiveFromTheStart)
{
    ASSERT_TRUE(configure([](auto& settings) { settings.sample_rate = 200e3; }));

    ASSERT_TRUE(session.execute(StartSimulation{}).ok());

    ASSERT_TRUE(awaitRms(0, 0.7071));
    EXPECT_NEAR(view().sampleRate, 200e3, 1.0);
}

TEST_F(LiveInstrumentTests, MeterChangesItsFunctionDuringTheRun)
{
    ASSERT_TRUE(configureMeter([](auto& settings) {
        settings.source = ChannelSource{.component_id = uuid(source), .pin = "positive"};
    }));
    ASSERT_TRUE(session.execute(StartSimulation{}).ok());
    ASSERT_TRUE(advanceUntil([&] { return std::abs(reading().alternating.value_or(0.0) - 0.7071) < 0.0071; }));

    ASSERT_TRUE(configureMeter([](auto& settings) { settings.function = "resistance"; }));

    EXPECT_TRUE(advanceUntil([&] { return reading().state == ReadingState::OverRange; }));
}

class LiveResistanceTests : public LiveInstrumentTests, public ::testing::WithParamInterface<double> {};

TEST_P(LiveResistanceTests, KnownResistorIsMeasured)
{
    constexpr int measured = 20;
    ASSERT_TRUE(session.execute(place(measured, "R2", "resistor", at(32, 16), {{"resistance", GetParam()}})).ok());
    ASSERT_TRUE(session.execute(AddWire{.id = uuid(21), .points = {at(30, 13), at(30, 16)}}).ok());
    ASSERT_TRUE(session.execute(AddWire{.id = uuid(22), .points = {at(32, 13), at(32, 14), at(34, 14), at(34, 16)}}).ok());
    ASSERT_TRUE(configureMeter([](auto& settings) { settings.function = "resistance"; }));

    ASSERT_TRUE(session.execute(StartSimulation{}).ok());

    EXPECT_TRUE(advanceUntil([&] {
        return std::abs(reading().resistance.value_or(0.0) - GetParam()) < GetParam() * 0.01;
    })) << reading().resistance.value_or(0.0);
}

INSTANTIATE_TEST_SUITE_P(EveryMagnitude, LiveResistanceTests, ::testing::Values(1.0, 10e3, 1e6, 10e6));

}
