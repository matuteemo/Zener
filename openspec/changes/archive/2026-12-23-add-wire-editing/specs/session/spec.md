# Spec Delta

## ADDED Requirements

### Requirement: Rejected movement of a wire end
The session SHALL reject a `move_wire_end` command that the circuit does not accept, with the code of its cause, and the circuit SHALL NOT change.

#### Scenario: Wire that does not exist
- **WHEN** the command names a UUID that is not a wire of the circuit
- **THEN** it is rejected with the code `unknown_element`

#### Scenario: Wire without length
- **WHEN** the new position is the other end of the wire
- **THEN** it is rejected with the code `invalid_circuit`

#### Scenario: Simulation in progress
- **WHEN** the simulation is running or paused
- **THEN** it is rejected with the code `simulation_active`
