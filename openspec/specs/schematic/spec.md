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
The netlist SHALL request a transient of 1000000 s with a maximum step of 20 us, or a smaller one when it is requested, and SHALL NOT make the simulator accumulate its history in memory. It SHALL use an integration method that does not add an oscillation that the circuit does not have, and tolerances that keep the decay of a resonance up to 20 kHz within 5 %. Accuracy goes before speed: a circuit with fast signals can run slower than real time.

#### Scenario: Analysis line
- **WHEN** a circuit is compiled
- **THEN** the netlist contains `.tran 20u 1e6 0 20u`, `.save none` and `.options method=gear reltol=1e-5`

#### Scenario: Smaller step
- **WHEN** a circuit is compiled with a maximum step of 5 us
- **THEN** no step of its simulation is longer than 5 us

#### Scenario: Resonance
- **WHEN** a pulse excites a series circuit of 10 Ohm and 10 mH that resonates at 3 kHz, 10 kHz or 20 kHz
- **THEN** its oscillation falls to 0.607 of its value in 1 ms, within 5 %

#### Scenario: Coil switched off
- **WHEN** a switch cuts the current of a coil of 0.1 H in series with 100 Ohm, without a diode
- **THEN** the voltage of the coil is below 1 mV after 1 ms, and the simulation continues

### Requirement: Circuits that cannot be simulated
Compilation SHALL fail for a circuit without ground, with only grounds or with an unconnected pin, and the error SHALL describe the cause. A pin is unconnected when its net has no other pin. Pins that their descriptor allows to stay unconnected SHALL NOT fail.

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

#### Scenario: Open pin of an instrument
- **WHEN** the second channel of an oscilloscope is connected to nothing
- **THEN** the circuit compiles and that pin has a node of its own

#### Scenario: Reference of an instrument
- **WHEN** the reference of an oscilloscope is connected to nothing
- **THEN** the circuit compiles and that pin is on the node `0`

### Requirement: Moving elements
The circuit SHALL move the given components and wires by an offset, and keep the position of every other component. A command that names an unknown element, or that leaves a coordinate that does not fit in 64 bits with sign, SHALL be rejected without changing the circuit.

#### Scenario: Several elements
- **WHEN** two components and the wire between them are moved together
- **THEN** all their points move by the same offset and the nets do not change

#### Scenario: Unknown element
- **WHEN** a command moves an existing component and a UUID that the circuit does not have
- **THEN** it is rejected and nothing moves

#### Scenario: Out of range
- **WHEN** the offset leaves a pin at a coordinate that does not fit
- **THEN** the command is rejected and the circuit does not change

### Requirement: Wires that follow
The end of a wire that lies on a pin of a moved component, or on a moved wire, SHALL move with it. The wire SHALL keep its other end, and all its segments SHALL stay horizontal or vertical.

#### Scenario: Movement along the wire
- **WHEN** a component moves in the direction of the straight wire that ends on its pin
- **THEN** the wire changes its length and gets no corner

#### Scenario: Movement across the wire
- **WHEN** a component moves perpendicular to the straight wire that ends on its pin
- **THEN** the wire gets one corner and both ends stay connected

#### Scenario: Repeated movement
- **WHEN** a component joined by a wire moves ten times in different directions, and no other element touches the wire
- **THEN** the wire never has more than one corner more than at the start

#### Scenario: Branch on the wire
- **WHEN** another wire ends on a segment next to a corner that could slide
- **THEN** the corner does not slide and that wire stays connected

#### Scenario: Wire without length
- **WHEN** a component moves until its pin reaches the other end of the wire
- **THEN** the wire disappears and both pins stay connected

### Requirement: Deleting elements
The circuit SHALL remove the given components and wires and change nothing else. A command that names an unknown element SHALL be rejected without changing the circuit.

#### Scenario: Component with a wire
- **WHEN** a component is deleted and a wire that ended on it is not
- **THEN** the wire stays, with a loose end

#### Scenario: Free reference
- **WHEN** `R1` is deleted and another component is placed as `R1`
- **THEN** the placement is accepted

### Requirement: Changing parameters
The circuit SHALL change the given parameters of a component and keep the others. An unknown component or parameter, a value that is not finite, or a value not above zero for a parameter listed as positive SHALL be rejected without changing the circuit. The last rule SHALL also apply when a component is placed.

#### Scenario: One of several
- **WHEN** the voltage of a source changes to 9
- **THEN** the netlist has 9 V and the internal resistance keeps its value

#### Scenario: Resistance of zero
- **WHEN** a resistance changes to 0 or below, or a resistor is placed with it
- **THEN** the command is rejected with an error that names `resistance`

#### Scenario: UUID in another letter case
- **WHEN** an editing command names an element with its UUID in another letter case
- **THEN** the element is found

### Requirement: Names of the nets
The schematic SHALL give the name that the netlist uses for each net that has a pin. The net of the ground SHALL be `0`.

#### Scenario: Names used by the netlist
- **WHEN** the sample circuit is compiled
- **THEN** the line of each component contains the names of the nets of its pins

#### Scenario: Net without pins
- **WHEN** a wire touches no pin
- **THEN** its net has no name

### Requirement: Reference changes
The command `set_parameters` SHALL optionally change the reference of a component and the offset of its text. A new reference SHALL follow the rules of a placed component, and a rejected command SHALL change nothing.

#### Scenario: Letter case changed
- **WHEN** the reference `R1` changes to `r1` in a circuit where no other component has it
- **THEN** the component has the reference `r1`

#### Scenario: Reference of another component
- **WHEN** the reference of `R1` changes to `r2` in a circuit that has `R2`
- **THEN** the change is rejected and `R1` keeps its reference and parameters

### Requirement: Settings of the instruments
The circuit SHALL keep the settings of each instrument with its component. When a component is deleted, the channels that observe it SHALL return to their wired pin.

#### Scenario: Instrument moved
- **WHEN** a configured oscilloscope is moved
- **THEN** it keeps its settings

#### Scenario: Observed component deleted
- **WHEN** a channel observes the net of a pin of `R1` and `R1` is deleted
- **THEN** the channel observes its own pin

### Requirement: Moving one end of a wire
The circuit SHALL move the first or the last point of a wire to a given position. The wire SHALL keep its UUID and its other end, all its segments SHALL stay horizontal or vertical, and no other element SHALL change. A command that names no wire of the circuit, or whose position is the other end of the wire, SHALL be rejected without changing the circuit.

#### Scenario: End moved to another pin
- **WHEN** a wire joins `R1` and `R2` and its end on `R2` moves to a free pin of `R3`
- **THEN** the wire joins `R1` and `R3`, and the pin of `R2` is no longer on that net

#### Scenario: Loose end
- **WHEN** the end moves to a place without pins or wires
- **THEN** the wire stays with a loose end there and its other end stays connected

#### Scenario: Other wires on the same pin
- **WHEN** two wires end on a pin and the end of one of them moves away
- **THEN** the other wire stays connected to the pin

#### Scenario: Wire that does not exist
- **WHEN** the command names a component or a UUID that the circuit does not have
- **THEN** it is rejected and the circuit does not change

#### Scenario: Wire without length
- **WHEN** the new position is the other end of the wire
- **THEN** it is rejected and the circuit does not change

### Requirement: Route of a detached end
The new route of a wire SHALL NOT touch the place that its end left, unless the end moves in line with its segment and past that place, or the rest of the wire already touched it.

#### Scenario: Movement across a straight wire
- **WHEN** the end of a straight horizontal wire moves straight down from its pin
- **THEN** the wire gets a corner and does not touch the pin

#### Scenario: Movement away from the wire
- **WHEN** the end of a straight horizontal wire moves down and to the side opposite to the wire
- **THEN** the wire gets a corner and does not touch the pin

#### Scenario: Movement along the wire
- **WHEN** the end of a straight wire moves towards its other end
- **THEN** the wire gets shorter, gets no corner and does not touch the pin

#### Scenario: Movement in line past the pin
- **WHEN** the end of a straight wire moves in line to the other side of its pin
- **THEN** the wire gets longer and still touches the pin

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
