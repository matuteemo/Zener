# schematic Specification

## Purpose

Holds the circuit that the user sees, works out which pins are connected and compiles it into a SPICE netlist.

## Requirements

### Requirement: Component placement
The circuit SHALL accept a component with a unique UUID, a unique reference, a known library identifier, a position, a rotation in steps of 90 degrees and optional parameter values.

#### Scenario: Default parameters
- **WHEN** a resistor is placed without a resistance
- **THEN** the circuit reports the default resistance of its descriptor

#### Scenario: Repeated reference
- **WHEN** a component with the reference `r1` is placed in a circuit that already has `R1`
- **THEN** the placement is rejected and the circuit does not change

#### Scenario: Repeated UUID
- **WHEN** a component or a wire uses the UUID of an element that the circuit already has, in any letter case
- **THEN** it is rejected and the circuit does not change

#### Scenario: Reference that could alter the netlist
- **WHEN** a component is placed with a reference that is not a letter followed by letters or digits
- **THEN** the placement is rejected

#### Scenario: Unknown component or parameter
- **WHEN** a placement names a library identifier or a parameter that does not exist
- **THEN** it is rejected and the circuit does not change

#### Scenario: Pin out of range
- **WHEN** the position of a component leaves one of its pins at a coordinate that does not fit in 64 bits with sign
- **THEN** the placement is rejected and the circuit does not change

#### Scenario: Placement that its schema forbids
- **WHEN** a placement that was not read from JSON has a rotation of 45, a parameter equal to NaN or an `id` that is not a UUID
- **THEN** it is rejected and the circuit does not change

### Requirement: Wires
The circuit SHALL accept a wire as a list of at least two points whose consecutive segments are horizontal or vertical and have a length above zero.

#### Scenario: Diagonal segment
- **WHEN** a wire joins (0, 0) with (10, 10)
- **THEN** it is rejected and the circuit does not change

#### Scenario: Wire that its schema forbids
- **WHEN** a wire that was not read from JSON has an `id` that is not a UUID
- **THEN** it is rejected and the circuit does not change

### Requirement: Connectivity
Two elements SHALL be connected when a pin or a point of a wire lies on a pin or a wire of the other. The points of a wire are its ends and every point between them, corners included. Wires that cross where neither has a point SHALL NOT be connected.

#### Scenario: Wire between two pins
- **WHEN** a wire goes from a pin of one component to a pin of another
- **THEN** both pins belong to the same net

#### Scenario: T junction
- **WHEN** a wire ends in the middle of a segment of another wire
- **THEN** both wires belong to the same net

#### Scenario: Corner on another wire
- **WHEN** a corner of a wire lies on another wire
- **THEN** both wires belong to the same net

#### Scenario: Overlapping segments
- **WHEN** a middle segment of a wire runs over part of another wire, and the ends of both lie outside the other
- **THEN** both wires belong to the same net

#### Scenario: Crossing
- **WHEN** two wires cross and neither has a point at the crossing
- **THEN** they belong to different nets

#### Scenario: Rotated component
- **WHEN** a component with a pin at (-5080000, 0) is placed at the origin with a rotation of 90 degrees
- **THEN** that pin connects at (0, -5080000), because `y` points down and rotation is clockwise

### Requirement: Netlist compilation
The compiler SHALL turn a circuit and a component resolver into a netlist for a live simulation. The same circuit SHALL always produce the same netlist.

#### Scenario: Ground
- **WHEN** a net contains a ground component
- **THEN** its SPICE node is `0`

#### Scenario: Sample circuit
- **WHEN** the sample circuit is compiled and simulated with its switch closed
- **THEN** the LED current is within 1 % of 12.75 mA

### Requirement: Live analysis settings
The netlist SHALL request a transient of 1000000 s with a maximum step of 20 us, and SHALL NOT make the simulator accumulate its history in memory.

#### Scenario: Analysis line
- **WHEN** a circuit is compiled
- **THEN** the netlist contains `.tran 20u 1e6 0 20u` and `.save none`

### Requirement: Circuits that cannot be simulated
Compilation SHALL fail for a circuit without ground, with only grounds or with an unconnected pin, and the error SHALL describe the cause. A pin is unconnected when its net has no other pin.

#### Scenario: No ground
- **WHEN** a circuit without a ground component is compiled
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
