# Spec Delta

## MODIFIED Requirements

### Requirement: Circuits that cannot be simulated
Compilation SHALL fail for a circuit without ground, with only ground components or with an unconnected pin, and the error SHALL describe the cause. A circuit has a ground when it has a ground component or a component that provides the ground. A pin is unconnected when its net has no other pin. Pins that their descriptor allows to stay unconnected SHALL NOT fail.

#### Scenario: No ground
- **WHEN** a circuit without a ground component and without a component that provides the ground is compiled
- **THEN** compilation fails with an error that mentions the missing ground

#### Scenario: Ground inside a component
- **WHEN** a component that provides the ground feeds a resistor between its pin and another component that provides the ground, and there is no ground component
- **THEN** the circuit compiles

#### Scenario: Amplifier without ground
- **WHEN** a circuit has an operational amplifier fed by a source with two pins, and nothing provides the ground
- **THEN** compilation fails with an error that mentions the missing ground

#### Scenario: Only grounds
- **WHEN** a circuit whose components are all grounds is compiled
- **THEN** compilation fails with an error that says there is nothing to simulate

#### Scenario: Unconnected pin
- **WHEN** a pin of `R1` is connected to nothing
- **THEN** compilation fails with an error that names `R1` and the pin

#### Scenario: Wire that reaches no other pin
- **WHEN** a wire starts at a pin of `R1` and reaches no other pin
- **THEN** compilation fails with an error that names `R1` and the pin

#### Scenario: Open pin of an instrument
- **WHEN** the second channel of an oscilloscope is connected to nothing
- **THEN** the circuit compiles and that pin has a node of its own

#### Scenario: Reference of an instrument
- **WHEN** the reference of an oscilloscope is connected to nothing
- **THEN** the circuit compiles and that pin is on the node `0`
