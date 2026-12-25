# Spec Delta

## MODIFIED Requirements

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

## ADDED Requirements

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
