#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/contracts/IComponentResolver.hpp>

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace zener::schematic::samples {

inline constexpr std::int64_t pinOffset = 5080000;

inline std::string uuid(int number)
{
    return "5b0c7f0e-3a52-4c55-9a0e-0d5a3f1f6a" + std::to_string(10 + number);
}

inline std::string upperCaseUuid(int number)
{
    return "5B0C7F0E-3A52-4C55-9A0E-0D5A3F1F6A" + std::to_string(10 + number);
}

inline std::vector<contracts::Pin> horizontalPins(std::string left, std::string right)
{
    return {{.name = std::move(left), .position = {.x = -pinOffset, .y = 0}},
            {.name = std::move(right), .position = {.x = pinOffset, .y = 0}}};
}

class FakeResolver final : public contracts::IComponentResolver {
public:
    std::optional<contracts::ComponentDescriptor> resolve(std::string_view libraryId) const override
    {
        const auto found = descriptors.find(libraryId);
        return found == descriptors.end() ? std::nullopt : std::optional{found->second};
    }

private:
    std::map<std::string, contracts::ComponentDescriptor, std::less<>> descriptors{
        {"resistor",
         {.id = "resistor",
          .pins = horizontalPins("1", "2"),
          .parameters = {{"resistance", 1000.0}},
          .model = {"R{ref} {pin.1} {pin.2} {param.resistance}"}}},
        {"measured_resistor",
         {.id = "measured_resistor",
          .pins = horizontalPins("1", "2"),
          .parameters = {{"resistance", 1000.0}},
          .model = {"R{ref} {pin.1} {ref}_s {param.resistance}", "V{ref}_sense {ref}_s {pin.2} 0"},
          .current = "V{ref}_sense"}},
        {"source",
         {.id = "source",
          .pins = horizontalPins("positive", "negative"),
          .parameters = {{"voltage", 5.0}},
          .model = {"V{ref} {pin.positive} {pin.negative} {param.voltage}"}}},
        {"lamp",
         {.id = "lamp",
          .pins = horizontalPins("anode", "cathode"),
          .parameters = {},
          .model = {"D{ref} {pin.anode} {ref}_k D{ref}_model", "V{ref}_sense {ref}_k {pin.cathode} 0",
                    ".model D{ref}_model D(IS=1e-20)"}}},
        {"rated_resistor",
         {.id = "rated_resistor",
          .pins = horizontalPins("1", "2"),
          .parameters = {{"resistance", 1000.0}, {"power_rating", 0.25}},
          .model = {"R{ref} {pin.1} {pin.2} {param.resistance}"},
          .limits = {{{.name = "power",
                       .quantity = "power",
                       .vector = "@r{ref}[p]",
                       .maximum_parameter = "power_rating"}}}}},
        {"rectifier",
         {.id = "rectifier",
          .pins = horizontalPins("anode", "cathode"),
          .parameters = {},
          .model = {"D{ref} {pin.anode} {pin.cathode} D{ref}_model", ".model D{ref}_model D(IS=1e-9)"},
          .limits = {{{.name = "reverse_voltage",
                       .quantity = "voltage",
                       .pins = {{"cathode", "anode"}},
                       .maximum = 75.0},
                      {.name = "current",
                       .quantity = "current",
                       .vector = "@d{ref}[id]",
                       .maximum = 0.2,
                       .either_sign = true}}}}},
        {"probe",
         {.id = "probe",
          .pins = {{.name = "input", .position = {.x = -pinOffset, .y = 0}},
                   {.name = "reference", .position = {.x = pinOffset, .y = 0}}},
          .parameters = {},
          .model = {"R{ref} {pin.input} {pin.reference} 10meg"},
          .open_pins = {{"input"}},
          .grounded_pins = {{"reference"}}}},
        {"supply",
         {.id = "supply",
          .pins = {{.name = "output", .position = {}}},
          .parameters = {{"voltage", 5.0}},
          .model = {"V{ref} {pin.output} 0 {param.voltage}"},
          .provides_ground = true}},
        {"amplifier",
         {.id = "amplifier",
          .pins = horizontalPins("vcc", "vee"),
          .parameters = {},
          .model = {"R{ref} {pin.vcc} {pin.vee} 10k", "E{ref} {ref}_x 0 {pin.vcc} {pin.vee} 1"}}},
        {"ground",
         {.id = "ground", .pins = {{.name = "gnd", .position = {}}}, .parameters = {}, .model = {}}}};
};

inline contracts::PlaceComponent placement(int number, std::string reference, std::string libraryId,
                                           contracts::Point position = {})
{
    return {.id = uuid(number),
            .reference = std::move(reference),
            .library_id = std::move(libraryId),
            .position = position,
            .rotation = 0,
            .parameters = {}};
}

inline contracts::AddWire wire(int number, std::vector<contracts::Point> points)
{
    return {.id = uuid(number), .points = std::move(points)};
}

}
