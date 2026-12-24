#include "CircuitRun.hpp"

#include <gtest/gtest.h>

#include <vector>

namespace {

using zener::real_components::CircuitRun;
using zener::real_components::InputChange;
using zener::real_components::Part;
using zener::real_components::valueAt;

class InstrumentCircuitTests : public CircuitRun {};

TEST_F(InstrumentCircuitTests, ChannelLoadsAWeakSource)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}},
                                  {"R1", "resistor", {1, 2}, {{"resistance", 1e6}}},
                                  {"XSC1", "oscilloscope", {2, 101, 102}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.02));

    EXPECT_NEAR(valueAt(node("XSC1_1"), 0.01), 4.5455, 0.0455);
    EXPECT_NEAR(valueAt(node("XSC1_2"), 0.01), 0.0, 1e-6);
}

TEST_F(InstrumentCircuitTests, MeterMeasuresBetweenTwoNodesWithoutGround)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}},
                                  {"R1", "resistor", {1, 2}},
                                  {"R2", "resistor", {2, 3}},
                                  {"R3", "resistor", {3, 0}},
                                  {"XMM1", "multimeter", {101, 3, 2}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.02));

    EXPECT_NEAR(valueAt(node("XMM1_v"), 0.01), 1.6667, 0.0167);
}

TEST_F(InstrumentCircuitTests, MeterMeasuresACurrentInSeries)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}},
                                  {"R1", "resistor", {1, 2}},
                                  {"XMM1", "multimeter", {2, 0, 101}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.02));

    EXPECT_NEAR(valueAt(branch("VXMM1_shunt"), 0.01), 5e-3, 5e-5);
}

TEST_F(InstrumentCircuitTests, UnconnectedInstrumentsDoNotChangeTheCircuit)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}},
                                  {"R1", "resistor", {1, 2}},
                                  {"R2", "resistor", {2, 0}},
                                  {"XSC1", "oscilloscope", {101, 102, 103}},
                                  {"XMM1", "multimeter", {104, 105, 106}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.02));

    EXPECT_NEAR(valueAt(voltage(2), 0.01), 2.5, 0.001);
    EXPECT_NEAR(valueAt(node("XSC1_1"), 0.01), 0.0, 1e-6);
    EXPECT_NEAR(valueAt(node("XMM1_v"), 0.01), 0.0, 1e-6);
    EXPECT_NEAR(valueAt(branch("VXMM1_shunt"), 0.01), 0.0, 1e-9);
}

TEST_F(InstrumentCircuitTests, TestCurrentFollowsTheTestSource)
{
    const std::vector<Part> parts{{"V1", "dc_source", {1, 0}},
                                  {"R1", "resistor", {1, 0}},
                                  {"R2", "resistor", {2, 0}, {{"resistance", 1e4}}},
                                  {"XMM1", "multimeter", {101, 0, 2}}};

    ASSERT_NO_FATAL_FAILURE(run(parts, 0.04, {InputChange{0.01, "VXMM1_control", 1.0}}));

    EXPECT_NEAR(valueAt(branch("VXMM1_test"), 0.005), 0.0, 1e-9);
    EXPECT_NEAR(valueAt(branch("VXMM1_test"), 0.035), 50.02e-6, 0.5e-6);
}

}
