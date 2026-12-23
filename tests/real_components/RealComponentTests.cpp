#include <zener/contracts/Placeholders.hpp>
#include <zener/contracts/TextComparison.hpp>
#include <zener/library/ComponentLibrary.hpp>
#include <zener/schematic/NetlistCompiler.hpp>
#include <zener/schematic/Schematic.hpp>
#include <zener/sim/SimClient.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <limits>
#include <map>
#include <string>
#include <thread>
#include <vector>

namespace {

using namespace std::chrono_literals;

using zener::contracts::Circuit;
using zener::contracts::Point;
using zener::schematic::Schematic;
using zener::sim::SimClient;

using Parameters = std::map<std::string, double>;

constexpr double settlingSeconds = 0.1;
constexpr double tolerance = 0.01;

struct Part {
    std::string reference;
    std::string libraryId;
    Parameters parameters;
};

std::string uuid(int number)
{
    return "5b0c7f0e-3a52-4c55-9a0e-0d5a3f1f6a" + std::to_string(10 + number);
}

Point at(std::int64_t column, std::int64_t row)
{
    return {.x = column * 2540000, .y = row * 2540000};
}

double currentAfter(SimClient& client, const std::string& source, double seconds)
{
    const auto deadline = std::chrono::steady_clock::now() + 10s;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto samples = client.poll();
        const auto channel = std::ranges::find_if(client.channels(), [&](const auto& candidate) {
            return zener::contracts::equalIgnoringCase(candidate.name, source + "#branch");
        });
        for (const auto& sample : samples) {
            if (channel != client.channels().end() && sample.channelId == channel->id
                && sample.simTimeSeconds > seconds) {
                return sample.value;
            }
        }
        std::this_thread::sleep_for(1ms);
    }
    ADD_FAILURE() << "no current of " << source << ": " << client.lastError();
    return std::numeric_limits<double>::quiet_NaN();
}

class RealComponentTests : public ::testing::Test {
protected:
    Circuit loopOf(const Parameters& source, const std::vector<Part>& parts) const
    {
        Schematic schematic{library};
        schematic.place({.id = uuid(1), .reference = "V1", .library_id = "dc_source", .parameters = source});
        schematic.place({.id = uuid(2), .reference = "GND1", .library_id = "ground", .position = at(0, 2)});
        int number = 3;
        std::int64_t column = 0;
        for (const auto& part : parts) {
            schematic.place({.id = uuid(number++),
                             .reference = part.reference,
                             .library_id = part.libraryId,
                             .position = at(column + 2, -2),
                             .parameters = part.parameters});
            column += 4;
        }
        auto corners = std::vector{at(column, -2), at(column, 2)};
        if (column > 0) {
            corners.push_back(at(0, 2));
        }
        schematic.add({.id = uuid(number), .points = corners});
        return schematic.circuit();
    }

    double suppliedCurrent(const Circuit& circuit) const
    {
        SimClient client{ZENER_SPICE_WORKER_PATH, zener::schematic::compileNetlist(circuit, library)};
        return -currentAfter(client, "vv1", settlingSeconds);
    }

    double suppliedCurrentWithTheSwitchClosed(const Circuit& circuit) const
    {
        SimClient client{ZENER_SPICE_WORKER_PATH, zener::schematic::compileNetlist(circuit, library)};
        currentAfter(client, "vv1", 0.0);
        client.setInput("VS1_control", 1.0);
        return -currentAfter(client, "vv1", 2 * settlingSeconds);
    }

    Circuit sampleCircuit(const Parameters& led = {}) const
    {
        return loopOf({}, {{"S1", "switch", {}}, {"R1", "resistor", {{"resistance", 220.0}}}, {"D1", "led", led}});
    }

    const zener::library::ComponentLibrary library{ZENER_COMPONENTS_DIR};
};

TEST_F(RealComponentTests, ShortedSourceIsLimitedByItsInternalResistance)
{
    const auto circuit = loopOf({{"voltage", 5.0}, {"internal_resistance", 0.5}}, {});

    const auto current = suppliedCurrent(circuit);

    EXPECT_NEAR(current, 10.0, 10.0 * tolerance);
}

TEST_F(RealComponentTests, ClosedSwitchSharesTheVoltageWithItsLoad)
{
    constexpr double load = 100.0;
    const auto circuit = loopOf({{"voltage", 5.0}, {"internal_resistance", 0.1}},
                                {{"S1", "switch", {{"closed_resistance", 100.0}}},
                                 {"R1", "resistor", {{"resistance", load}}}});

    const auto current = suppliedCurrentWithTheSwitchClosed(circuit);

    EXPECT_NEAR(current * load, 2.5, 2.5 * tolerance);
}

TEST_F(RealComponentTests, SeriesResistanceLowersTheCurrentOfTheLed)
{
    const auto usual = suppliedCurrentWithTheSwitchClosed(sampleCircuit({{"series_resistance", 2.0}}));

    const auto lowered = suppliedCurrentWithTheSwitchClosed(sampleCircuit({{"series_resistance", 200.0}}));

    EXPECT_LT(lowered, 0.75 * usual);
}

TEST_F(RealComponentTests, DefaultValuesKeepTheCurrentOfTheSampleCircuit)
{
    const auto circuit = sampleCircuit();

    const auto current = suppliedCurrentWithTheSwitchClosed(circuit);

    EXPECT_TRUE(circuit.components.front().parameters.contains("internal_resistance"));
    EXPECT_NEAR(current, 12.75e-3, 12.75e-3 * tolerance);
}

TEST_F(RealComponentTests, ClosedSwitchGivesMatchingSeriesCurrentsWithOppositeSourceSign)
{
    const auto circuit = sampleCircuit();
    SimClient client{ZENER_SPICE_WORKER_PATH, zener::schematic::compileNetlist(circuit, library)};
    currentAfter(client, "vv1", 0.0);

    client.setInput("VS1_control", 1.0);

    for (const auto& [reference, libraryId, expected] :
         std::vector<std::tuple<std::string, std::string, double>>{{"V1", "dc_source", -12.75e-3},
                                                                   {"S1", "switch", 12.75e-3},
                                                                   {"R1", "resistor", 12.75e-3},
                                                                   {"D1", "led", 12.75e-3}}) {
        const auto descriptor = library.resolve(libraryId);
        ASSERT_TRUE(descriptor.has_value() && descriptor->current.has_value()) << reference;
        const auto source = zener::contracts::replacePlaceholders(*descriptor->current, [&](std::string_view name) {
            return name == "ref" ? std::optional{reference} : std::nullopt;
        });
        EXPECT_NEAR(currentAfter(client, source, 2 * settlingSeconds), expected, 12.75e-3 * tolerance) << reference;
    }
}

}
