#include "SampleCircuits.hpp"

#include <zener/contracts/WatchedLimit.hpp>
#include <zener/schematic/NetlistCompiler.hpp>
#include <zener/schematic/Schematic.hpp>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace {

using ::testing::Contains;
using ::testing::IsEmpty;
using ::testing::UnorderedElementsAre;
using zener::contracts::WatchedLimit;
using zener::schematic::compileLimits;
using zener::schematic::compileNetlist;
using zener::schematic::Schematic;
using zener::schematic::samples::FakeResolver;
using zener::schematic::samples::pinOffset;
using zener::schematic::samples::placement;
using zener::schematic::samples::uuid;
using zener::schematic::samples::wire;

WatchedLimit powerOf(int component, const std::string& vector, double maximum)
{
    return {.componentId = uuid(component), .name = "power", .quantity = "power", .signal = vector, .maximum = maximum};
}

WatchedLimit reverseVoltageOf(int component, const std::string& cathode, const std::string& anode)
{
    return {.componentId = uuid(component),
            .name = "reverse_voltage",
            .quantity = "voltage",
            .signal = cathode,
            .reference = anode,
            .maximum = 75.0};
}

WatchedLimit currentOf(int component, const std::string& vector)
{
    return {.componentId = uuid(component),
            .name = "current",
            .quantity = "current",
            .signal = vector,
            .maximum = 0.2,
            .eitherSign = true};
}

class LimitsOfCircuitTests : public ::testing::Test {
protected:
    LimitsOfCircuitTests()
    {
        schematic.place(placement(1, "V1", "source"));
        schematic.place(placement(2, "GND1", "ground", {.x = pinOffset, .y = 0}));
    }

    void placeLoad(const std::string& libraryId, const std::string& reference)
    {
        schematic.place(placement(3, reference, libraryId, {.x = 0, .y = 100}));
        schematic.add(wire(10, {{.x = -pinOffset, .y = 0}, {.x = -pinOffset, .y = 100}}));
        schematic.add(wire(11, {{.x = pinOffset, .y = 0}, {.x = pinOffset, .y = 100}}));
    }

    const FakeResolver resolver;
    Schematic schematic{resolver};
};

TEST_F(LimitsOfCircuitTests, EveryComponentHasTheLimitsOfItsOwnPins)
{
    placeLoad("rectifier", "D1");
    schematic.place(placement(4, "D2", "rectifier", {.x = -2 * pinOffset, .y = 0}));
    schematic.place(placement(5, "GND2", "ground", {.x = -3 * pinOffset, .y = 0}));

    const auto limits = compileLimits(schematic.circuit(), resolver);

    EXPECT_THAT(limits, UnorderedElementsAre(reverseVoltageOf(3, "0", "1"), currentOf(3, "@dD1[id]"),
                                             reverseVoltageOf(4, "1", "0"), currentOf(4, "@dD2[id]")));
}

TEST_F(LimitsOfCircuitTests, EditedRatingIsTheMaximumOfItsLimit)
{
    placeLoad("rated_resistor", "R1");
    auto circuit = schematic.circuit();
    circuit.components.back().parameters["power_rating"] = 1.0;

    const auto limits = compileLimits(circuit, resolver);

    EXPECT_THAT(limits, UnorderedElementsAre(powerOf(3, "@rR1[p]", 1.0)));
}

TEST_F(LimitsOfCircuitTests, CircuitWithoutRatedComponentsHasNoLimits)
{
    placeLoad("lamp", "D1");

    const auto limits = compileLimits(schematic.circuit(), resolver);

    EXPECT_THAT(limits, IsEmpty());
}

TEST_F(LimitsOfCircuitTests, DeviceVectorOfALimitIsSavedByTheNetlist)
{
    placeLoad("rated_resistor", "R1");

    const auto netlist = compileNetlist(schematic.circuit(), resolver);

    EXPECT_THAT(netlist, Contains(".save @rR1[p]"));
}

TEST_F(LimitsOfCircuitTests, MissingRatingUsesItsDefault)
{
    placeLoad("rated_resistor", "R1");
    auto circuit = schematic.circuit();
    circuit.components.back().parameters = {{"resistance", 100.0}};

    const auto limits = compileLimits(circuit, resolver);

    EXPECT_THAT(limits, UnorderedElementsAre(powerOf(3, "@rR1[p]", 0.25)));
}

TEST_F(LimitsOfCircuitTests, MissingParameterOfTheModelUsesItsDefault)
{
    placeLoad("rated_resistor", "R1");
    auto circuit = schematic.circuit();
    circuit.components.back().parameters.clear();

    const auto netlist = compileNetlist(circuit, resolver);

    EXPECT_THAT(netlist, Contains("RR1 1 0 1000"));
}

}
