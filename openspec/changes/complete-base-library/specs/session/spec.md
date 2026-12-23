# Spec Delta

## MODIFIED Requirements

### Requirement: Simulation query
The session SHALL return the state, the speed as a percentage of real time, the last error, the position of every switch and push button, the position of every wiper and the brightness of every light.

#### Scenario: Paused
- **WHEN** a simulation with its LED lit is paused
- **THEN** the speed is 0 and the LED keeps its brightness

#### Scenario: Not simulating
- **WHEN** the simulation is stopped or failed
- **THEN** the speed and every brightness are 0

#### Scenario: New potentiometer
- **WHEN** a potentiometer is placed and the simulation is queried
- **THEN** its wiper is at 0.5

### Requirement: Events
The session SHALL notify its subscribers when the circuit, the simulation state, a switch or a wiper changes. Events SHALL be delivered on the thread that calls the session, after the change is visible to queries.

#### Scenario: State queried from an event
- **WHEN** a subscriber queries the session while it handles the event of a started simulation
- **THEN** the state is running

#### Scenario: End of a subscription
- **WHEN** a subscriber ends its subscription
- **THEN** it receives no further events

#### Scenario: Subscription ended from an event
- **WHEN** a subscriber ends its own subscription while it handles an event
- **THEN** it receives no further events and the other subscribers still receive that one

#### Scenario: Subscription made from an event
- **WHEN** a subscriber adds another subscription while it handles an event
- **THEN** the new one receives only the following events, and the other subscribers still receive that one

#### Scenario: Subscription that outlives the session
- **WHEN** a subscription ends after its session was destroyed
- **THEN** nothing happens

#### Scenario: Command without effect
- **WHEN** a command closes a switch that is already closed
- **THEN** it is accepted and no event is published

## ADDED Requirements

### Requirement: Wiper operation
A command SHALL move the wiper of a potentiometer to a position from 0 to 1 in any simulation state. The position SHALL be kept between runs.

#### Scenario: Moved during a run
- **WHEN** a potentiometer joins 5 V to ground and its wiper goes from 0.5 to 0.25 while running
- **THEN** the wiper goes from 2.5 V to 3.75 V, within 1 %, without restarting the simulation

#### Scenario: Moved before the run
- **WHEN** the wiper is moved to 0.25 while the simulation is stopped, and the simulation is then started
- **THEN** the wiper has 3.75 V, within 1 %

#### Scenario: Position out of range
- **WHEN** the command has the position -0.1 or 1.1
- **THEN** it is rejected with the code `invalid_position`

#### Scenario: Not a potentiometer
- **WHEN** the command names a component without a wiper
- **THEN** it is rejected with the code `not_a_potentiometer`

#### Scenario: Unknown component
- **WHEN** the command names a component that the circuit does not have
- **THEN** it is rejected with the code `unknown_component`
