# Spec Delta

## ADDED Requirements

### Requirement: Names of the nets
The schematic SHALL give the name that the netlist uses for each net that has a pin. The net of the ground SHALL be `0`.

#### Scenario: Names used by the netlist
- **WHEN** the sample circuit is compiled
- **THEN** the line of each component contains the names of the nets of its pins

#### Scenario: Net without pins
- **WHEN** a wire touches no pin
- **THEN** its net has no name
