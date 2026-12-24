# Spec Delta

## ADDED Requirements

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
