#include "SampleCircuits.hpp"

#include <zener/schematic/Connectivity.hpp>
#include <zener/schematic/Schematic.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <ostream>
#include <string>
#include <vector>

namespace {

using zener::contracts::Circuit;
using zener::contracts::Component;
using zener::contracts::Point;
using zener::contracts::Wire;
using zener::schematic::findNets;
using zener::schematic::Schematic;
using zener::schematic::samples::FakeResolver;
using zener::schematic::samples::pinOffset;
using zener::schematic::samples::placement;
using zener::schematic::samples::wire;

Component componentWithPin(Point position)
{
    return {.pins = {{.name = "1", .position = position}}};
}

TEST(ConnectivityTests, WireJoinsThePinsAtItsEnds)
{
    const Circuit circuit{.components = {componentWithPin({0, 0}), componentWithPin({10, 10})},
                          .wires = {{.points = {{0, 0}, {10, 0}, {10, 10}}}}};

    const auto nets = findNets(circuit);

    EXPECT_EQ(nets.componentPins.at(0).at(0), nets.componentPins.at(1).at(0));
    EXPECT_EQ(nets.componentPins.at(0).at(0), nets.wires.at(0));
}

TEST(ConnectivityTests, PinInTheMiddleOfAWireIsConnected)
{
    const Circuit circuit{.components = {componentWithPin({5, 0})}, .wires = {{.points = {{0, 0}, {10, 0}}}}};

    const auto nets = findNets(circuit);

    EXPECT_EQ(nets.componentPins.at(0).at(0), nets.wires.at(0));
}

TEST(ConnectivityTests, PinsAtTheSamePointAreConnected)
{
    const Circuit circuit{.components = {componentWithPin({5, 5}), componentWithPin({5, 5})}};

    const auto nets = findNets(circuit);

    EXPECT_EQ(nets.componentPins.at(0).at(0), nets.componentPins.at(1).at(0));
}

TEST(ConnectivityTests, PinBesideAWireIsNotConnected)
{
    const Circuit circuit{.components = {componentWithPin({5, 1}), componentWithPin({11, 0})},
                          .wires = {{.points = {{0, 0}, {10, 0}}}}};

    const auto nets = findNets(circuit);

    EXPECT_NE(nets.componentPins.at(0).at(0), nets.wires.at(0));
    EXPECT_NE(nets.componentPins.at(1).at(0), nets.wires.at(0));
}

TEST(ConnectivityTests, LastWireJoinsNetsThatWereApart)
{
    const Circuit circuit{.components = {componentWithPin({0, 0}), componentWithPin({30, 0})},
                          .wires = {{.points = {{0, 0}, {10, 0}}},
                                    {.points = {{20, 0}, {30, 0}}},
                                    {.points = {{10, 0}, {20, 0}}}}};

    const auto nets = findNets(circuit);

    EXPECT_EQ(nets.componentPins.at(0).at(0), nets.componentPins.at(1).at(0));
}

TEST(ConnectivityTests, WireAcrossTheWholeRangeConnectsAPin)
{
    constexpr auto minimum = std::numeric_limits<std::int64_t>::min();
    constexpr auto maximum = std::numeric_limits<std::int64_t>::max();
    const Circuit circuit{.components = {componentWithPin({0, maximum})},
                          .wires = {{.points = {{minimum, maximum}, {maximum, maximum}}}}};

    const auto nets = findNets(circuit);

    EXPECT_EQ(nets.componentPins.at(0).at(0), nets.wires.at(0));
}

TEST(ConnectivityTests, RotatedPinConnectsAtItsFinalPosition)
{
    const FakeResolver resolver;
    Schematic schematic{resolver};
    auto resistor = placement(1, "R1", "resistor");
    resistor.rotation = 90;
    schematic.place(resistor);
    schematic.add(wire(2, {{.x = 0, .y = -pinOffset}, {.x = 10, .y = -pinOffset}}));

    const auto nets = findNets(schematic.circuit());

    EXPECT_EQ(nets.componentPins.at(0).at(0), nets.wires.at(0));
    EXPECT_NE(nets.componentPins.at(0).at(1), nets.wires.at(0));
}

struct WirePair {
    std::string name;
    std::vector<Point> first;
    std::vector<Point> second;
};

std::ostream& operator<<(std::ostream& stream, const WirePair& pair)
{
    return stream << pair.name;
}

Circuit circuitOf(const WirePair& pair)
{
    return {.wires = {{.points = pair.first}, {.points = pair.second}}};
}

class JoinedWiresConnectivityTests : public ::testing::TestWithParam<WirePair> {};

TEST_P(JoinedWiresConnectivityTests, BothWiresShareANet)
{
    const auto circuit = circuitOf(GetParam());

    const auto nets = findNets(circuit);

    EXPECT_EQ(nets.wires.at(0), nets.wires.at(1));
}

INSTANTIATE_TEST_SUITE_P(
    EveryContact, JoinedWiresConnectivityTests,
    ::testing::Values(WirePair{"SharedEnd", {{0, 0}, {10, 0}}, {{10, 0}, {10, 10}}},
                      WirePair{"EndOnAHorizontalSegment", {{0, 0}, {20, 0}}, {{10, 0}, {10, 10}}},
                      WirePair{"EndOnAVerticalSegment", {{0, 0}, {0, 20}}, {{10, 10}, {0, 10}}},
                      WirePair{"EndOnASegmentDrawnBackwards", {{20, 0}, {0, 0}}, {{10, 0}, {10, 10}}},
                      WirePair{"CornerOnCorner", {{0, 0}, {10, 0}, {10, 10}}, {{10, -10}, {10, 0}, {20, 0}}},
                      WirePair{"MiddleSegmentOverAnotherWire",
                               {{0, 0}, {30, 0}},
                               {{10, 10}, {10, 0}, {20, 0}, {20, 10}}},
                      WirePair{"PointAtTheCrossing", {{0, 0}, {20, 0}}, {{10, -10}, {10, 0}, {10, 10}}}),
    [](const auto& test) { return test.param.name; });

class SeparateWiresConnectivityTests : public ::testing::TestWithParam<WirePair> {};

TEST_P(SeparateWiresConnectivityTests, EachWireHasItsOwnNet)
{
    const auto circuit = circuitOf(GetParam());

    const auto nets = findNets(circuit);

    EXPECT_NE(nets.wires.at(0), nets.wires.at(1));
}

INSTANTIATE_TEST_SUITE_P(
    EveryGap, SeparateWiresConnectivityTests,
    ::testing::Values(WirePair{"CrossingWithoutAPoint", {{0, 0}, {20, 0}}, {{10, -10}, {10, 10}}},
                      WirePair{"SameLineWithAGap", {{0, 0}, {10, 0}}, {{11, 0}, {20, 0}}},
                      WirePair{"Parallel", {{0, 0}, {10, 0}}, {{0, 1}, {10, 1}}}),
    [](const auto& test) { return test.param.name; });

}
