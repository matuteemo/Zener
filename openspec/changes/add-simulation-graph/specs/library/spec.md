# Spec Delta

## ADDED Requirements

### Requirement: Measured current
A component SHALL be able to declare the source of its model that measures its current. The current SHALL be positive when it flows through the component from its first pin to its second. The shipped source, resistor, switch and LED SHALL declare it, and the ground SHALL NOT.

#### Scenario: Same current in a series circuit
- **WHEN** the sample circuit runs with its switch closed
- **THEN** the currents of the switch, the resistor and the LED are 12.75 mA and the current of the source is -12.75 mA, within 1 %

#### Scenario: Unknown placeholder
- **WHEN** the current source of a descriptor contains a placeholder that the descriptor does not define
- **THEN** loading fails with an error that names the file and the placeholder
