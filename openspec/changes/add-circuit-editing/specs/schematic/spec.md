# Spec Delta

## ADDED Requirements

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
