#include "ProbeFixture.hpp"

#include <gtest/gtest.h>

#include <optional>

namespace {

using namespace zener::schematic::samples;

using zener::contracts::ComponentPin;
using zener::contracts::Point;

class ProbeMovementTests : public ProbeFixture {};

TEST_F(ProbeMovementTests, MoveComponentTakesTheProbesOfItsPins)
{
    schematic.place(voltageProbe(firstProbeId, "TP1", {.x = 2 * step, .y = 0}));
    schematic.place(currentProbe(secondProbeId, "TP2", resistorId, "1"));

    schematic.move({.element_ids = {uuid(resistorId)}, .offset = {.x = 0, .y = 3 * step}});

    ASSERT_EQ(probes().size(), 2U);
    EXPECT_EQ(probes()[0].position, (Point{.x = 2 * step, .y = 3 * step}));
    EXPECT_EQ(probes()[1].target, (ComponentPin{.component_id = uuid(resistorId), .pin = "1"}));
}

TEST_F(ProbeMovementTests, MoveWholeWireTakesItsProbe)
{
    schematic.add(wire(wireId, {{.x = 0, .y = 4 * step}, {.x = 8 * step, .y = 4 * step}}));
    schematic.place(voltageProbe(firstProbeId, "TP1", {.x = 3 * step, .y = 4 * step}));

    schematic.move({.element_ids = {uuid(wireId)}, .offset = {.x = step, .y = step}});

    ASSERT_EQ(probes().size(), 1U);
    EXPECT_EQ(probes()[0].position, (Point{.x = 4 * step, .y = 5 * step}));
}

TEST_F(ProbeMovementTests, MoveThatReroutesAWireLeavesItsProbeOnTheClosestPoint)
{
    schematic.add(wire(wireId, {{.x = 2 * step, .y = 0}, {.x = 6 * step, .y = 0}, {.x = 6 * step, .y = 4 * step}}));
    schematic.place(voltageProbe(firstProbeId, "TP1", {.x = 4 * step, .y = 0}));

    schematic.move({.element_ids = {uuid(resistorId)}, .offset = {.x = 0, .y = 2 * step}});

    ASSERT_EQ(probes().size(), 1U);
    EXPECT_EQ(probes()[0].position, (Point{.x = 4 * step, .y = 2 * step}));
}

TEST_F(ProbeMovementTests, MoveThatRemovesAWireLeavesItsProbeWhereTheEndsMeet)
{
    schematic.add(wire(wireId, {{.x = 2 * step, .y = 0}, {.x = 4 * step, .y = 0}}));
    schematic.place(voltageProbe(firstProbeId, "TP1", {.x = 3 * step, .y = 0}));

    schematic.move({.element_ids = {uuid(resistorId)}, .offset = {.x = 2 * step, .y = 0}});

    ASSERT_EQ(probes().size(), 1U);
    EXPECT_EQ(probes()[0].position, (Point{.x = 4 * step, .y = 0}));
}

TEST_F(ProbeMovementTests, MoveWireEndAwayFromAPinLeavesTheProbeOnThePin)
{
    schematic.add(wire(wireId, {{.x = 2 * step, .y = 0}, {.x = 6 * step, .y = 0}}));
    schematic.place(voltageProbe(firstProbeId, "TP1", {.x = 2 * step, .y = 0}));

    schematic.move({.wire_id = uuid(wireId), .end = "first", .position = {.x = 4 * step, .y = 0}});

    ASSERT_EQ(probes().size(), 1U);
    EXPECT_EQ(probes()[0].position, (Point{.x = 2 * step, .y = 0}));
}

TEST_F(ProbeMovementTests, MoveNamedProbesOnlyChangesTheOnesOfVoltage)
{
    schematic.place(voltageProbe(firstProbeId, "TP1", {.x = 2 * step, .y = 0}));
    schematic.place(currentProbe(secondProbeId, "TP2", resistorId, "1"));

    schematic.move({.element_ids = {uuid(firstProbeId), upperCaseUuid(secondProbeId)},
                    .offset = {.x = step, .y = 0}});

    ASSERT_EQ(probes().size(), 2U);
    EXPECT_EQ(probes()[0].position, (Point{.x = 3 * step, .y = 0}));
    EXPECT_EQ(probes()[1].target, (ComponentPin{.component_id = uuid(resistorId), .pin = "1"}));
}

TEST_F(ProbeMovementTests, RemoveComponentOnlyTakesItsCurrentProbes)
{
    schematic.place(currentProbe(firstProbeId, "TP1", resistorId, "1"));
    schematic.place(voltageProbe(secondProbeId, "TP2", {.x = 2 * step, .y = 0}));

    schematic.remove({.element_ids = {uuid(resistorId)}});

    ASSERT_EQ(probes().size(), 1U);
    EXPECT_EQ(probes()[0].reference, "TP2");
    EXPECT_EQ(probes()[0].position, (Point{.x = 2 * step, .y = 0}));
}

TEST_F(ProbeMovementTests, RemoveTheOnlyProbeGivesTheCircuitWithoutProbes)
{
    const auto before = schematic.circuit();
    schematic.place(voltageProbe(firstProbeId, "TP1", {}));
    ASSERT_NE(schematic.circuit(), before);

    schematic.remove({.element_ids = {uuid(firstProbeId)}});

    EXPECT_EQ(schematic.circuit(), before);
}

TEST_F(ProbeMovementTests, RemoveObservedProbeReturnsTheChannelToItsPin)
{
    schematic.place(voltageProbe(firstProbeId, "TP1", {}));
    schematic.configure({.component_id = uuid(resistorId),
                         .settings = {.function = "voltage", .sample_rate = 10e3, .probe_id = uuid(firstProbeId)}});
    ASSERT_EQ(probes().size(), 1U);

    schematic.remove({.element_ids = {uuid(firstProbeId)}});

    const auto& settings = schematic.circuit().components[0].multimeter;
    ASSERT_TRUE(settings.has_value());
    EXPECT_FALSE(settings->probe_id.has_value());
}

}
