#pragma once

#include "SampleCircuits.hpp"

#include <zener/schematic/Schematic.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace zener::schematic::samples {

inline constexpr std::int64_t step = 2540000;

inline constexpr int resistorId = 1;
inline constexpr int unmeasuredId = 2;
inline constexpr int groundId = 3;
inline constexpr int sourceId = 4;
inline constexpr int wireId = 5;
inline constexpr int otherWireId = 6;
inline constexpr int firstProbeId = 7;
inline constexpr int secondProbeId = 8;
inline constexpr int thirdProbeId = 9;

inline contracts::PlaceProbe voltageProbe(int number, std::string reference, contracts::Point position)
{
    return {.id = uuid(number), .reference = std::move(reference), .position = position};
}

inline contracts::PlaceProbe currentProbe(int number, std::string reference, int component, std::string pin)
{
    return {.id = uuid(number),
            .reference = std::move(reference),
            .target = contracts::ComponentPin{.component_id = uuid(component), .pin = std::move(pin)}};
}

inline std::string repeated(const std::string& text, std::size_t times)
{
    std::string result;
    for (std::size_t count = 0; count < times; ++count) {
        result += text;
    }
    return result;
}

class ProbeFixture : public ::testing::Test {
protected:
    void SetUp() override { schematic.place(placement(resistorId, "R1", "measured_resistor")); }

    std::vector<contracts::Probe> probes() const
    {
        return schematic.circuit().probes.value_or(std::vector<contracts::Probe>{});
    }

    void closeTheCircuit()
    {
        schematic.place(placement(sourceId, "V1", "source", {.x = 0, .y = 4 * step}));
        schematic.place(placement(groundId, "GND1", "ground", {.x = -2 * step, .y = 4 * step}));
        schematic.add(wire(wireId, {{.x = -2 * step, .y = 0}, {.x = -2 * step, .y = 4 * step}}));
        schematic.add(wire(otherWireId, {{.x = 2 * step, .y = 0}, {.x = 2 * step, .y = 4 * step}}));
    }

    FakeResolver resolver;
    Schematic schematic{resolver};
};

}
