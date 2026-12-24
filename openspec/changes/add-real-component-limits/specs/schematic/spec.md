# Spec Delta

## ADDED Requirements

### Requirement: Limits of a circuit
The compiler SHALL return, with the netlist, every limit of the placed components with its component, its name, what it measures in the netlist and its maximum. A circuit without limits SHALL produce the same netlist as before.

#### Scenario: Two transistors
- **WHEN** a circuit with two NPN transistors is compiled
- **THEN** each limit appears once for each transistor, with the nodes of its own pins

#### Scenario: Edited rating
- **WHEN** the power rating of a resistor changes from 0.25 W to 1 W
- **THEN** its limit has a maximum of 1 W

#### Scenario: Component without limits
- **WHEN** a circuit has only sources and generic LEDs
- **THEN** it has no limits

### Requirement: Default value of a missing parameter
When a placed component lacks a parameter that its descriptor defines, the compiler SHALL use the default value.

#### Scenario: Older circuit
- **WHEN** a circuit whose resistor has only its resistance is compiled
- **THEN** the netlist is valid and the limit of its power is 0.25 W
