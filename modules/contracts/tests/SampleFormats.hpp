#pragma once

#include <zener/contracts/Formats.hpp>

#include <ostream>
#include <string>
#include <variant>
#include <vector>

namespace zener::contracts::samples {

inline const std::string componentId{"5b0c7f0e-3a52-4c55-9a0e-0d5a3f1f6a01"};
inline const std::string wireId{"5b0c7f0e-3a52-4c55-9a0e-0d5a3f1f6a02"};
inline const std::string voltageProbeId{"5b0c7f0e-3a52-4c55-9a0e-0d5a3f1f6a03"};
inline const std::string currentProbeId{"5b0c7f0e-3a52-4c55-9a0e-0d5a3f1f6a04"};

inline PlaceComponent placeComponent()
{
    return {.id = componentId,
            .reference = "R1",
            .library_id = "resistor",
            .position = {.x = 2540000, .y = -5080000},
            .rotation = 90,
            .parameters = {{"resistance", 220.5}}};
}

inline AddWire addWire()
{
    return {.id = wireId, .points = {{.x = 0, .y = 0}, {.x = 2540000, .y = 0}}};
}

inline MoveElements moveElements()
{
    return {.element_ids = {componentId, wireId}, .offset = {.x = -2540000, .y = 5080000}};
}

inline OscilloscopeSettings oscilloscopeSettings()
{
    return {.channel_1 = {.volts_per_division = 0.5,
                          .position = -1.5,
                          .bandwidth = 1000.0,
                          .source = ChannelSource{.component_id = componentId, .pin = "1"}},
            .channel_2 = {.volts_per_division = 2.0, .position = 0.0},
            .trigger = {.channel = 2, .slope = "falling", .level = 0.25, .mode = "normal"},
            .spectrum = {.enabled = true, .points = 131072},
            .seconds_per_division = 1e-3,
            .delay = -2e-3,
            .vertical_divisions = 10,
            .sample_rate = 200e3};
}

inline MultimeterSettings multimeterSettings()
{
    return {.function = "current",
            .sample_rate = 10e3,
            .bandwidth = 500.0,
            .source = ChannelSource{.component_id = componentId}};
}

inline OscilloscopeSettings oscilloscopeSettingsWithAProbe()
{
    auto settings = oscilloscopeSettings();
    settings.channel_2.probe_id = voltageProbeId;
    return settings;
}

inline MultimeterSettings multimeterSettingsWithAProbe()
{
    return {.function = "current", .sample_rate = 10e3, .probe_id = currentProbeId};
}

struct NamedCommand {
    std::string name;
    Command command;
};

inline std::ostream& operator<<(std::ostream& stream, const NamedCommand& sample)
{
    return stream << sample.name;
}

inline std::vector<NamedCommand> everyCommand()
{
    static_assert(std::variant_size_v<Command> == 22);
    return {{"PlaceComponent", placeComponent()},
            {"AddWire", addWire()},
            {"MoveElements", moveElements()},
            {"MoveWireEnd",
             MoveWireEnd{.wire_id = wireId, .end = "last", .position = {.x = 5080000, .y = -2540000}}},
            {"DeleteElements", DeleteElements{.element_ids = {componentId, wireId}}},
            {"SetParameters", SetParameters{.component_id = componentId, .parameters = {{"resistance", 4700.0}}}},
            {"StartSimulation", StartSimulation{}},
            {"PauseSimulation", PauseSimulation{}},
            {"ResumeSimulation", ResumeSimulation{}},
            {"StopSimulation", StopSimulation{}},
            {"SetSwitch", SetSwitch{.component_id = componentId, .closed = true}},
            {"SetWiper", SetWiper{.component_id = componentId, .position = 0.25}},
            {"ConfigureOscilloscope",
             ConfigureOscilloscope{.component_id = componentId, .settings = oscilloscopeSettings()}},
            {"ConfigureMultimeter",
             ConfigureMultimeter{.component_id = componentId, .settings = multimeterSettings()}},
            {"PlaceVoltageProbe",
             PlaceProbe{.id = voltageProbeId, .reference = "TP1", .position = Point{.x = 2540000, .y = 0}}},
            {"PlaceCurrentProbe",
             PlaceProbe{.id = currentProbeId,
                        .reference = "TP2",
                        .target = ComponentPin{.component_id = componentId, .pin = "2"}}},
            {"MoveProbe",
             MoveProbe{.probe_id = currentProbeId, .target = ComponentPin{.component_id = componentId, .pin = "1"}}},
            {"SetProbeLabel", SetProbeLabel{.probe_id = voltageProbeId, .label = "V_out 1"}},
            {"ConfigureOscilloscopeWithAProbe",
             ConfigureOscilloscope{.component_id = componentId, .settings = oscilloscopeSettingsWithAProbe()}},
            {"ConfigureMultimeterWithAProbe",
             ConfigureMultimeter{.component_id = componentId, .settings = multimeterSettingsWithAProbe()}},
            {"Undo", Undo{}},
            {"Redo", Redo{}},
            {"NewProject", NewProject{}},
            {"OpenProject", OpenProject{.path = "/projects/filter"}},
            {"SaveProject", SaveProject{}},
            {"SaveProjectWithEveryField",
             SaveProject{.path = "/projects/filter", .replace_outside_changes = true}}};
}

inline Circuit circuit()
{
    return {.components = {{.id = componentId,
                            .library_id = "resistor",
                            .reference = "R1",
                            .position = {.x = 2540000, .y = 0},
                            .rotation = 180,
                            .parameters = {{"resistance", 220.0}},
                            .pins = {{.name = "1", .position = {.x = 7620000, .y = 0}},
                                     {.name = "2", .position = {.x = -2540000, .y = 0}}}}},
            .wires = {{.id = wireId, .points = {{.x = 7620000, .y = 0}, {.x = 7620000, .y = 2540000}}}}};
}

inline Circuit circuitWithProbes()
{
    auto result = circuit();
    result.components.front().oscilloscope = oscilloscopeSettingsWithAProbe();
    result.probes = {{{.id = voltageProbeId,
                       .reference = "TP1",
                       .label = "V_out 1",
                       .position = Point{.x = 7620000, .y = 2540000}},
                      {.id = currentProbeId,
                       .reference = "TP2",
                       .target = ComponentPin{.component_id = componentId, .pin = "2"}}}};
    return result;
}

inline Circuit circuitWithInstruments()
{
    auto result = circuit();
    result.components.push_back(result.components.front());
    result.components.front().oscilloscope = oscilloscopeSettings();
    result.components.back().multimeter = multimeterSettings();
    return result;
}

inline OscilloscopeSettings oscilloscopeSettingsWithAntiAlias()
{
    auto settings = oscilloscopeSettings();
    settings.spectrum.anti_alias = true;
    settings.spectrum.oversampling = 8;
    return settings;
}

inline Command configureWithAntiAlias()
{
    return ConfigureOscilloscope{.component_id = componentId, .settings = oscilloscopeSettingsWithAntiAlias()};
}

inline Circuit circuitWithAntiAlias()
{
    auto result = circuitWithInstruments();
    result.components.front().oscilloscope = oscilloscopeSettingsWithAntiAlias();
    return result;
}

inline ComponentDescriptor plainDescriptor()
{
    return {.id = "resistor",
            .pins = {{.name = "1", .position = {.x = -5080000, .y = 0}},
                     {.name = "2", .position = {.x = 5080000, .y = 0}}},
            .parameters = {{"resistance", 1000.0}},
            .model = {"R{ref} {pin.1} {pin.2} {param.resistance}"}};
}

inline ComponentDescriptor descriptorWithEveryField()
{
    auto descriptor = plainDescriptor();
    descriptor.positive = {"resistance"};
    descriptor.control = "V{ref}_control";
    descriptor.wiper = "V{ref}_wiper";
    descriptor.current = "V{ref}_sense";
    descriptor.light = Light{.source = "V{ref}_sense", .nominal_current = 0.02};
    descriptor.open_pins = {{"1"}};
    descriptor.grounded_pins = {{"2"}};
    descriptor.provides_ground = true;
    descriptor.instrument = Instrument{.kind = "multimeter",
                                       .voltages = {"{ref}_v"},
                                       .currents = {"V{ref}_shunt", "V{ref}_test"},
                                       .test_source = "V{ref}_control"};
    return descriptor;
}

inline ComponentDescriptor descriptorWithARealPart()
{
    auto descriptor = plainDescriptor();
    descriptor.part = Part{.manufacturer = "Acme",
                           .number = "R-1000",
                           .package = "Axial",
                           .datasheet = "https://example.com/r-1000.pdf"};
    descriptor.limits = {{{.name = "voltage",
                           .quantity = "voltage",
                           .pins = {{"1", "2"}},
                           .maximum = 250.0,
                           .either_sign = true},
                          {.name = "power",
                           .quantity = "power",
                           .vector = "@r{ref}[p]",
                           .maximum_parameter = "power_rating"}}};
    descriptor.tolerances = {{"resistance", 0.05}};
    descriptor.pads = {{{.pin = "1", .number = "1", .type = "passive"},
                        {.pin = "2", .number = "2", .type = "passive"}}};
    descriptor.sources = {{{.subject = "power_rating", .origin = "assumption"}}};
    return descriptor;
}

}
