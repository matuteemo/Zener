# Spec Delta

## ADDED Requirements

### Requirement: Circuit rebuilt from its saved form
A saved circuit SHALL be rebuilt equal to the original, in the same order, under the same rules as the commands that create its elements. A parameter that the library added after the circuit was saved SHALL take its default value. A circuit that breaks a rule SHALL be rejected as a whole, with an error that names the cause.

#### Scenario: Complete circuit
- **WHEN** a circuit with rotated components, moved reference texts, wires, both kinds of probes, labels and configured instruments is rebuilt
- **THEN** the result is equal to the original

#### Scenario: Probes that exchanged their names
- **WHEN** the label of `TP1` is `TP2` and the label of `TP2` is `TP1`
- **THEN** the result is equal to the original

#### Scenario: Parameter added to the library
- **WHEN** the saved `R1` does not have a parameter that its component has in the library
- **THEN** the circuit is rebuilt and `R1` has the default value of that parameter

#### Scenario: Broken rule
- **WHEN** the saved circuit has a repeated UUID, a repeated reference, a diagonal wire or a parameter that its component does not have
- **THEN** it is rejected

### Requirement: Saved component that no longer matches
A saved circuit SHALL be rejected when the library does not have one of its components, or has it with other pins.

#### Scenario: Unknown component
- **WHEN** the saved circuit has a component that the library does not have
- **THEN** it is rejected with an error that names the component

#### Scenario: Pin in another place
- **WHEN** a pin of `R1` is in another position than the one that the library gives
- **THEN** the circuit is rejected with an error that names `R1`
