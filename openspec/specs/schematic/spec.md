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

### Requirement: Moving elements
The circuit SHALL move the given components, wires and voltage probes by an offset, and keep the position of every other component. A command that names an unknown element, or that leaves a coordinate that does not fit in 64 bits with sign, SHALL be rejected without changing the circuit.

#### Scenario: Several elements
- **WHEN** two components and the wire between them are moved together
- **THEN** all their points move by the same offset and the nets do not change

#### Scenario: Unknown element
- **WHEN** a command moves an existing component and a UUID that the circuit does not have
- **THEN** it is rejected and nothing moves

#### Scenario: Out of range
- **WHEN** the offset leaves a pin at a coordinate that does not fit
- **THEN** the command is rejected and the circuit does not change

#### Scenario: Current probe in the selection
- **WHEN** a command names a current probe and not its component
- **THEN** it is accepted and the probe stays on its pin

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
The circuit SHALL remove the given components, wires and probes, and the current probes of a removed component, and change nothing else. A command that names an unknown element SHALL be rejected without changing the circuit.

#### Scenario: Component with a wire
- **WHEN** a component is deleted and a wire that ended on it is not
- **THEN** the wire stays, with a loose end

#### Scenario: Free reference
- **WHEN** `R1` is deleted and another component is placed as `R1`
- **THEN** the placement is accepted

#### Scenario: Component with probes
- **WHEN** `R1` is deleted while a current probe is on its first pin and a voltage probe is on its second
- **THEN** the current probe disappears and the voltage probe stays in its place

#### Scenario: Last probe
- **WHEN** the only probe of a circuit is deleted
- **THEN** the circuit is equal to one that never had probes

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
The circuit SHALL keep the settings of each instrument with its component. When a component or a probe is deleted, the channels that observe it SHALL return to their wired pin.

#### Scenario: Instrument moved
- **WHEN** a configured oscilloscope is moved
- **THEN** it keeps its settings

#### Scenario: Observed component deleted
- **WHEN** a channel observes the net of a pin of `R1` and `R1` is deleted
- **THEN** the channel observes its own pin

#### Scenario: Observed probe deleted
- **WHEN** a channel observes a probe and the probe is deleted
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

### Requirement: Probe placement
The circuit SHALL accept a probe with a unique UUID and either a position, for voltage, or a pin of a component whose descriptor declares its measured current, for current. A probe that moves SHALL keep its kind. A rejected command SHALL change nothing.

#### Scenario: Both places
- **WHEN** a probe is placed with a position and a pin, or with neither
- **THEN** it is rejected

#### Scenario: Current that cannot be measured
- **WHEN** a current probe is placed on the base of a transistor
- **THEN** it is rejected with an error that names the component and says that its current cannot be measured

#### Scenario: Pin that does not exist
- **WHEN** a current probe is placed on the pin `3` of a resistor
- **THEN** it is rejected with an error that names the pin

#### Scenario: Change of kind
- **WHEN** a voltage probe is moved to a pin given as a target
- **THEN** it is rejected and the probe stays in its place

#### Scenario: Probe on nothing
- **WHEN** a voltage probe is placed where there is no pin and no wire
- **THEN** it is accepted

### Requirement: Names of the probes
A probe SHALL be named by its label or, without one, by its reference, which follows the format of the reference of a component. A label SHALL accept any text of up to 40 characters, counted as letters and not as bytes, on one line that is not only spaces, and an empty one SHALL remove it. Two probes SHALL NOT have the same reference or the same name, without regard to letter case.

#### Scenario: Free text
- **WHEN** a probe gets the label `V_out 1`
- **THEN** it is accepted and the probe is named `V_out 1`

#### Scenario: Label removed
- **WHEN** the probe `TP1` has a label and gets an empty one
- **THEN** it is named `TP1`

#### Scenario: Repeated name
- **WHEN** a probe has the label `output` and another one gets the label `Output`
- **THEN** the command is rejected and the second probe keeps its name

#### Scenario: Reference of a component
- **WHEN** the circuit has a component `TP1` and a probe is placed with the reference `TP1`
- **THEN** it is accepted

### Requirement: Net of a probe
The schematic SHALL give the net of each voltage probe: the one of a pin in its position or, without a pin, the one of the first wire of the circuit that passes through it. A probe that touches nothing SHALL have no net.

#### Scenario: Middle of a segment
- **WHEN** a voltage probe is in the middle of a segment of a wire
- **THEN** it has the net of that wire

#### Scenario: Crossing without connection
- **WHEN** a voltage probe is where two wires cross without a connection
- **THEN** it has the net of the first one and both wires keep different nets

#### Scenario: Empty place
- **WHEN** a voltage probe touches no pin and no wire
- **THEN** it has no net

### Requirement: Probes outside the netlist
A probe SHALL NOT change the netlist, the names of the nets or the errors of a circuit.

#### Scenario: Same netlist
- **WHEN** the sample circuit is compiled without probes, and then with one probe of each kind
- **THEN** both netlists are identical

#### Scenario: Probe on an unconnected pin
- **WHEN** a pin of `R1` is connected to nothing but a voltage probe
- **THEN** compilation fails with an error that names `R1` and the pin

### Requirement: Probes that follow
A voltage probe on a pin SHALL move with the component of that pin. One that is on a wire and on no pin SHALL stay on that wire: with the same offset when the whole wire moves, and at the closest point of the new route when only a part does. A current probe SHALL stay on its pin.

#### Scenario: Component moved
- **WHEN** `R1` moves with a voltage probe on one pin and a current probe on the other
- **THEN** both probes are on the same pins as before

#### Scenario: Wire with a new route
- **WHEN** a voltage probe is on a wire and the component at one end moves so that the wire leaves the place of the probe
- **THEN** the probe is on the new route, at the point closest to its previous place

#### Scenario: Wire that disappears
- **WHEN** a voltage probe is on a wire and its two ends meet
- **THEN** the probe is at the place where they met

#### Scenario: Wire detached from a pin
- **WHEN** a voltage probe is on a pin and the end of the wire on that pin moves away
- **THEN** the probe stays on the pin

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
