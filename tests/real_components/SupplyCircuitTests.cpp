#include "CircuitRun.hpp"

#include <gtest/gtest.h>

#include <vector>

namespace {

using zener::real_components::CircuitRun;
using zener::real_components::Part;
using zener::real_components::valueAt;

class SupplyCircuitTests : public CircuitRun {};

TEST_F(SupplyCircuitTests, SuppliesOfBothSignsRunWithoutAGroundComponent)
{
    const std::vector<Part> parts{{"V1", "dc_supply", {1}, {{"voltage", 5.0}}},
                                  {"R1", "resistor", {1, 2}},
                                  {"R2", "resistor", {2, 3}},
                                  {"V2", "dc_supply", {3}, {{"voltage", -12.0}}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.01));

    EXPECT_NEAR(valueAt(voltage(2), 0.005), -3.5, 0.035);
}

TEST_F(SupplyCircuitTests, InvertedAcSupplyMatchesTheSourceWithTwoPins)
{
    const zener::real_components::Parameters wave{{"amplitude", -2.0}, {"frequency", 100.0}, {"offset", 0.5}};
    const std::vector<Part> parts{{"V1", "ac_source", {1, 0}, wave},
                                  {"R1", "resistor", {1, 0}},
                                  {"V2", "ac_supply", {2}, wave},
                                  {"R2", "resistor", {2, 0}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.02));

    EXPECT_NEAR(valueAt(voltage(2), 0.0025), -1.5, 0.015);
    for (const auto& [time, value] : voltage(2)) {
        EXPECT_NEAR(value, valueAt(voltage(1), time), 0.02) << time;
    }
}

}
