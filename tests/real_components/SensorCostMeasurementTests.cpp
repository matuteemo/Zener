#include <zener/library/ComponentLibrary.hpp>
#include <zener/session/FileProjectStore.hpp>
#include <zener/session/Session.hpp>
#include <zener/sim/SpiceSimulator.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <iostream>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {

using namespace std::chrono_literals;

using Clock = std::chrono::steady_clock;

struct ChainCase {
    int resistors;
    bool hasSensors;
};

void PrintTo(const ChainCase& chain, std::ostream* output)
{
    *output << chain.resistors << (chain.hasSensors ? " with" : " without") << " sensors";
}

class ChosenLibrary : public zener::contracts::IComponentResolver {
public:
    explicit ChosenLibrary(bool withSensors) : hasSensors{withSensors} {}

    std::optional<zener::contracts::ComponentDescriptor> resolve(std::string_view id) const override
    {
        auto descriptor = shipped.resolve(id);
        if (descriptor && id == "resistor" && !hasSensors) {
            descriptor->model = {"R{ref} {pin.1} {pin.2} {param.resistance}"};
        }
        return descriptor;
    }

private:
    const zener::library::ComponentLibrary shipped{ZENER_COMPONENTS_DIR};
    bool hasSensors;
};

std::string uuid(int number)
{
    return "5b0c7f0e-3a52-4c55-9a0e-0d5a3f1f" + std::to_string(6000 + number);
}

zener::contracts::Point at(int column, int row)
{
    return {.x = column * 2540000LL, .y = row * 2540000LL};
}

void drawChain(zener::session::ISession& session, int resistors)
{
    std::vector<zener::contracts::Command> commands{
        zener::contracts::PlaceComponent{.id = uuid(1), .reference = "V1", .library_id = "dc_source"},
        zener::contracts::PlaceComponent{
            .id = uuid(2), .reference = "GND1", .library_id = "ground", .position = at(0, 2)}};
    for (int index = 0; index < resistors; ++index) {
        commands.push_back(zener::contracts::PlaceComponent{.id = uuid(3 + index),
                                                            .reference = "R" + std::to_string(index + 1),
                                                            .library_id = "resistor",
                                                            .position = at(4 * index + 2, -2)});
    }
    commands.push_back(zener::contracts::AddWire{
        .id = uuid(3 + resistors), .points = {at(4 * resistors, -2), at(4 * resistors, 2), at(0, 2)}});
    for (const auto& command : commands) {
        const auto result = session.execute(command);
        ASSERT_TRUE(result.ok()) << result.message;
    }
}

double percentile99(std::vector<double> values)
{
    std::ranges::sort(values);
    return values.at(values.size() * 99 / 100);
}

class SensorCostMeasurementTests : public ::testing::TestWithParam<ChainCase> {};

TEST_P(SensorCostMeasurementTests, SpeedAndQueryTimeOfAResistorChain)
{
    const auto chain = GetParam();
    const ChosenLibrary library{chain.hasSensors};
    zener::sim::SpiceSimulator simulator{ZENER_SPICE_WORKER_PATH};
    zener::session::FileProjectStore store;
    zener::session::Session session{library, simulator, store};
    ASSERT_NO_FATAL_FAILURE(drawChain(session, chain.resistors));
    const zener::session::Signal signal = zener::session::NetVoltage{session.nets().componentPins.at(0).at(0)};
    ASSERT_TRUE(session.execute(zener::contracts::StartSimulation{}).ok());
    std::vector<double> frames;

    const auto start = Clock::now();
    while (Clock::now() < start + 4s) {
        const auto begin = Clock::now();
        session.advance();
        const auto samples = session.samples(signal);
        const auto view = session.simulation();
        frames.push_back(std::chrono::duration<double, std::milli>(Clock::now() - begin).count());
        std::this_thread::sleep_until(begin + 16ms);
    }

    const auto history = session.samples(signal).value_or(std::vector<zener::session::Sample>{});
    ASSERT_FALSE(history.empty()) << session.simulation().lastError;
    const auto wallSeconds = std::chrono::duration<double>(Clock::now() - start).count();
    std::cout << ::testing::PrintToString(chain) << ": " << 100 * history.back().time / wallSeconds
              << " % of real time, p99 frame " << percentile99(frames) << " ms\n";
}

INSTANTIATE_TEST_SUITE_P(Chains, SensorCostMeasurementTests,
                         ::testing::Values(ChainCase{10, false}, ChainCase{10, true}, ChainCase{50, false},
                                           ChainCase{50, true}, ChainCase{100, false}, ChainCase{100, true},
                                           ChainCase{200, false}, ChainCase{200, true}),
                         [](const auto& tested) {
                             return "R" + std::to_string(tested.param.resistors)
                                    + (tested.param.hasSensors ? "WithSensors" : "WithoutSensors");
                         });

}
