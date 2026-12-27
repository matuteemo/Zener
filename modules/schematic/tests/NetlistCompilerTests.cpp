#include "SampleCircuits.hpp"

#include <zener/schematic/Connectivity.hpp>
#include <zener/schematic/InvalidCircuit.hpp>
#include <zener/schematic/NetlistCompiler.hpp>
#include <zener/schematic/Schematic.hpp>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <ostream>
#include <string>
#include <vector>

namespace {

using ::testing::Contains;
using ::testing::ElementsAre;
using ::testing::HasSubstr;
using zener::contracts::PlaceComponent;
using zener::schematic::compileNetlist;
using zener::schematic::findNets;
using zener::schematic::InvalidCircuit;
using zener::schematic::nameNets;
using zener::schematic::Schematic;
using zener::schematic::samples::FakeResolver;
using zener::schematic::samples::pinOffset;
using zener::schematic::samples::placement;
using zener::schematic::samples::wire;

constexpr auto supplyX = -pinOffset;
constexpr auto groundX = pinOffset;

class NetlistCompilerTests : public ::testing::Test {
protected:
    void placeSourceAndGround()
    {
        schematic.place(placement(1, "V1", "source"));
        schematic.place(placement(2, "GND1", "ground", {.x = groundX, .y = 0}));
    }

    void placeLoad(const PlaceComponent& load)
    {
        auto moved = load;
        moved.position = {.x = 0, .y = 100};
        schematic.place(moved);
        schematic.add(wire(10, {{.x = supplyX, .y = 0}, {.x = supplyX, .y = 100}}));
        schematic.add(wire(11, {{.x = groundX, .y = 0}, {.x = groundX, .y = 100}}));
    }

    std::vector<std::string> compile() const { return compileNetlist(schematic.circuit(), resolver); }

    std::string compilationError() const
    {
        try {
            compile();
        } catch (const InvalidCircuit& error) {
            return error.what();
        }
        return "compiled";
    }

    const FakeResolver resolver;
    Schematic schematic{resolver};
};

TEST_F(NetlistCompilerTests, CircuitBecomesACompleteLiveNetlist)
{
    placeSourceAndGround();
    placeLoad(placement(3, "R1", "resistor"));

    const auto netlist = compile();

    EXPECT_THAT(netlist, ElementsAre("Zener", ".save none", ".options method=gear reltol=1e-5", "RR1 1 0 1000",
                                     "VV1 1 0 5", ".tran 20u 1e6 0 20u", ".end"));
}

TEST_F(NetlistCompilerTests, OrderOfPlacementDoesNotChangeTheNetlist)
{
    placeSourceAndGround();
    placeLoad(placement(3, "R1", "resistor"));
    auto reversed = schematic.circuit();
    std::ranges::reverse(reversed.components);
    std::ranges::reverse(reversed.wires);

    const auto netlist = compileNetlist(reversed, resolver);

    EXPECT_THAT(netlist, Contains("RR1 1 0 1000"));
    EXPECT_EQ(netlist, compile());
}

TEST_F(NetlistCompilerTests, EveryGroundIsNodeZero)
{
    schematic.place(placement(1, "V1", "source"));
    schematic.place(placement(2, "R1", "resistor", {.x = -2 * pinOffset, .y = 0}));
    schematic.place(placement(3, "GND1", "ground", {.x = pinOffset, .y = 0}));
    schematic.place(placement(4, "GND2", "ground", {.x = -3 * pinOffset, .y = 0}));

    const auto netlist = compile();

    EXPECT_THAT(netlist, Contains("RR1 0 1 1000"));
    EXPECT_THAT(netlist, Contains("VV1 1 0 5"));
}

TEST_F(NetlistCompilerTests, EveryLineOfAModelUsesTheReference)
{
    placeSourceAndGround();
    placeLoad(placement(3, "D1", "lamp"));

    const auto netlist = compile();

    EXPECT_THAT(netlist, Contains("DD1 1 D1_k DD1_model"));
    EXPECT_THAT(netlist, Contains("VD1_sense D1_k 0 0"));
    EXPECT_THAT(netlist, Contains(".model DD1_model D(IS=1e-20)"));
}

struct WrittenValue {
    double value;
    std::string text;
};

std::ostream& operator<<(std::ostream& stream, const WrittenValue& written)
{
    return stream << written.text;
}

class ParameterNetlistCompilerTests : public NetlistCompilerTests,
                                      public ::testing::WithParamInterface<WrittenValue> {};

TEST_P(ParameterNetlistCompilerTests, ValueKeepsItsWholePrecision)
{
    auto resistor = placement(3, "R1", "resistor");
    resistor.parameters = {{"resistance", GetParam().value}};
    placeSourceAndGround();
    placeLoad(resistor);

    const auto netlist = compile();

    EXPECT_THAT(netlist, Contains("RR1 1 0 " + GetParam().text));
}

INSTANTIATE_TEST_SUITE_P(EveryMagnitude, ParameterNetlistCompilerTests,
                         ::testing::Values(WrittenValue{220.0, "220"},
                                           WrittenValue{0.1 + 0.2, "0.30000000000000004"},
                                           WrittenValue{4.7e-12, "4.7e-12"}, WrittenValue{1e300, "1e+300"},
                                           WrittenValue{-5.0, "-5"}));

TEST_F(NetlistCompilerTests, CircuitWithoutGroundFailsMentioningIt)
{
    schematic.place(placement(1, "V1", "source"));
    placeLoad(placement(3, "R1", "resistor"));

    const auto message = compilationError();

    EXPECT_THAT(message, HasSubstr("ground"));
}

TEST_F(NetlistCompilerTests, EmptyCircuitFailsMentioningTheGround)
{
    const auto message = compilationError();

    EXPECT_THAT(message, HasSubstr("ground"));
}

TEST_F(NetlistCompilerTests, SuppliesWithTheirOwnGroundNeedNoGroundComponent)
{
    auto negative = placement(3, "V2", "supply", {.x = pinOffset, .y = 0});
    negative.parameters = {{"voltage", -12.0}};
    schematic.place(placement(1, "V1", "supply", {.x = -pinOffset, .y = 0}));
    schematic.place(placement(2, "R1", "resistor"));
    schematic.place(negative);

    const auto netlist = compile();

    EXPECT_THAT(netlist, Contains("RR1 1 2 1000"));
    EXPECT_THAT(netlist, Contains("VV1 1 0 5"));
    EXPECT_THAT(netlist, Contains("VV2 2 0 -12"));
}

TEST_F(NetlistCompilerTests, UnconnectedSupplyFailsNamingItsPin)
{
    schematic.place(placement(1, "V1", "supply"));

    const auto message = compilationError();

    EXPECT_THAT(message, HasSubstr("V1"));
    EXPECT_THAT(message, HasSubstr("'output'"));
}

TEST_F(NetlistCompilerTests, AmplifierModelThatUsesNodeZeroIsNotAGround)
{
    schematic.place(placement(1, "V1", "source"));
    placeLoad(placement(2, "U1", "amplifier"));

    const auto message = compilationError();

    EXPECT_THAT(message, HasSubstr("ground"));
}

TEST_F(NetlistCompilerTests, CircuitOfOnlyGroundsHasNothingToSimulate)
{
    schematic.place(placement(1, "GND1", "ground"));
    schematic.place(placement(2, "GND2", "ground", {.x = 10, .y = 0}));

    const auto message = compilationError();

    EXPECT_THAT(message, HasSubstr("nothing to simulate"));
}

TEST_F(NetlistCompilerTests, UnconnectedPinFailsNamingItAndItsComponent)
{
    placeSourceAndGround();
    schematic.place(placement(3, "R1", "resistor", {.x = 2 * pinOffset, .y = 0}));
    schematic.place(placement(4, "R2", "resistor", {.x = -2 * pinOffset, .y = 0}));
    schematic.add(wire(5, {{.x = -3 * pinOffset, .y = 0}, {.x = -3 * pinOffset, .y = 10}, {.x = groundX, .y = 10},
                           {.x = groundX, .y = 0}}));

    const auto message = compilationError();

    EXPECT_THAT(message, HasSubstr("R1"));
    EXPECT_THAT(message, HasSubstr("'2'"));
}

TEST_F(NetlistCompilerTests, WireThatReachesNoOtherPinLeavesItsPinUnconnected)
{
    schematic.place(placement(1, "V1", "source"));
    schematic.place(placement(2, "GND1", "ground", {.x = groundX, .y = 0}));
    schematic.place(placement(3, "R1", "resistor", {.x = -2 * pinOffset, .y = 0}));
    schematic.add(wire(4, {{.x = -3 * pinOffset, .y = 0}, {.x = -3 * pinOffset, .y = 10}}));

    const auto message = compilationError();

    EXPECT_THAT(message, HasSubstr("R1"));
    EXPECT_THAT(message, HasSubstr("'1'"));
}

TEST_F(NetlistCompilerTests, NameNetsMatchesTheNodesOfTheCompiledNetlist)
{
    placeSourceAndGround();
    placeLoad(placement(3, "R1", "resistor"));
    const auto circuit = schematic.circuit();
    const auto nets = findNets(circuit);

    const auto names = nameNets(circuit);

    ASSERT_EQ(names.size(), 2U);
    const auto& sourcePins = nets.componentPins.at(0);
    ASSERT_TRUE(names.contains(sourcePins.at(0)));
    ASSERT_TRUE(names.contains(sourcePins.at(1)));
    EXPECT_EQ(names.at(sourcePins.at(1)), "0");
    EXPECT_THAT(compile(), Contains("VV1 " + names.at(sourcePins.at(0)) + " " + names.at(sourcePins.at(1)) + " 5"));
}

TEST_F(NetlistCompilerTests, NetWithoutPinsHasNoName)
{
    placeSourceAndGround();
    placeLoad(placement(3, "R1", "resistor"));
    schematic.add(wire(20, {{.x = 0, .y = 500}, {.x = 100, .y = 500}}));
    const auto circuit = schematic.circuit();
    const auto nets = findNets(circuit);

    const auto names = nameNets(circuit);

    EXPECT_EQ(names.size(), 2U);
    EXPECT_FALSE(names.contains(nets.wires.back()));
}

TEST_F(NetlistCompilerTests, SmallerStepIsWrittenInTheAnalysis)
{
    placeSourceAndGround();
    placeLoad(placement(3, "R1", "resistor"));

    const auto netlist = compileNetlist(schematic.circuit(), resolver, 5e-6);

    EXPECT_THAT(netlist, Contains(".tran 5e-06 1e6 0 5e-06"));
}

TEST_F(NetlistCompilerTests, UnconnectedInstrumentHasAnOpenInputAndAGroundedReference)
{
    placeSourceAndGround();
    placeLoad(placement(3, "R1", "resistor"));
    schematic.place(placement(4, "XP1", "probe", {.x = 0, .y = 1000}));

    const auto netlist = compile();

    EXPECT_THAT(netlist, Contains("RR1 1 0 1000"));
    EXPECT_THAT(netlist, Contains("RXP1 2 0 10meg"));
}

TEST_F(NetlistCompilerTests, ConnectedReferenceIsNotGrounded)
{
    schematic.place(placement(1, "V1", "source"));
    schematic.place(placement(2, "R1", "resistor", {.x = 2 * pinOffset, .y = 0}));
    schematic.place(placement(3, "GND1", "ground", {.x = 3 * pinOffset, .y = 0}));
    schematic.place(placement(4, "GND2", "ground", {.x = supplyX, .y = 0}));
    schematic.place(placement(5, "XP1", "probe", {.x = 0, .y = 100}));
    schematic.add(wire(6, {{.x = pinOffset, .y = 0}, {.x = pinOffset, .y = 100}}));

    const auto netlist = compile();

    EXPECT_THAT(netlist, Contains("RR1 1 0 1000"));
    EXPECT_THAT(netlist, Contains("RXP1 2 1 10meg"));
}

}
