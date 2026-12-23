# session Specification

## Purpose

Single entry point to a Zener project for the interface, agents and tests: it executes commands, answers queries, publishes events and controls the live simulation.

## Requirements

### Requirement: Changes only through commands
Every change to the circuit or the simulation SHALL be made by a command that can be written as JSON. Queries SHALL NOT change anything.

#### Scenario: Sample circuit
- **WHEN** the commands of the sample circuit are executed on an empty session
- **THEN** all are accepted and the circuit has five components

### Requirement: Rejected commands
A command that cannot be applied SHALL return an error with a stable code and a readable message, leave the circuit and the simulation as they were, and publish no event.

#### Scenario: Command out of place
- **WHEN** the simulation is paused while none is running
- **THEN** the command is rejected with the code `simulation_not_running`

#### Scenario: Stop without a run
- **WHEN** the simulation is stopped while it is already stopped
- **THEN** the command is rejected with the code `simulation_not_running`

#### Scenario: Resume without a pause
- **WHEN** the simulation is resumed while it is stopped, running or failed
- **THEN** the command is rejected with the code `simulation_not_paused`

#### Scenario: Circuit that cannot be simulated
- **WHEN** a simulation is started and the circuit has no ground
- **THEN** the command is rejected with the code `invalid_circuit` and the simulation stays stopped

### Requirement: Simulation control
The session SHALL start, pause, resume and stop the simulation of its circuit, and report one of the states stopped, running, paused or failed.

#### Scenario: Full cycle
- **WHEN** start, pause, resume and stop are executed in that order
- **THEN** the state becomes running, paused, running and stopped

#### Scenario: Immediate state
- **WHEN** a running simulation is paused and the session is queried before it advances again
- **THEN** the state is paused and the speed is 0

#### Scenario: Restart
- **WHEN** a simulation is started after another one stopped or failed
- **THEN** it runs from time zero and the previous error is cleared

#### Scenario: Start while active
- **WHEN** start is executed while the simulation is running or paused
- **THEN** it is rejected with the code `simulation_active`

#### Scenario: Stop after a failure
- **WHEN** stop is executed while the simulation is failed
- **THEN** the state is stopped and the error is empty

### Requirement: Circuit locked while simulating
Commands that edit the circuit SHALL be rejected while the simulation is running or paused.

#### Scenario: Edit during a run
- **WHEN** a component is placed while the simulation is running
- **THEN** the command is rejected with the code `simulation_active`

### Requirement: Switch operation
A command SHALL open or close a switch in any simulation state. The position SHALL be kept between runs, and a new switch SHALL be open.

#### Scenario: Switch closed during a run
- **WHEN** the switch of the sample circuit is closed while it is running
- **THEN** the brightness of the LED rises from below 0.01 to 0.64, within 0.01, without restarting the simulation

#### Scenario: Switch closed before the run
- **WHEN** the switch is closed while the simulation is stopped, and the simulation is then started
- **THEN** the LED lights up

#### Scenario: UUID in another letter case
- **WHEN** the command names a switch with its UUID in upper case and the circuit has it in lower case
- **THEN** the switch is operated

#### Scenario: Not a switch
- **WHEN** the command names a component that is not a switch
- **THEN** it is rejected with the code `not_a_switch`

#### Scenario: Unknown switch
- **WHEN** the command names a component that the circuit does not have
- **THEN** it is rejected with the code `unknown_component`

### Requirement: Circuit query
The session SHALL return every component with its UUID, library identifier, reference, position, rotation, parameters and pins, and every wire with its UUID and points. Each pin SHALL have its name and its final position in the circuit.

#### Scenario: Data to draw the circuit
- **WHEN** the circuit is queried after loading the sample
- **THEN** every pin position already includes the position and rotation of its component

### Requirement: Net query
The session SHALL return the net of every pin and every wire of the circuit. Two elements SHALL have the same net only when they are connected.

#### Scenario: Nets of the sample circuit
- **WHEN** the nets are queried after loading the sample
- **THEN** the pins that a wire joins have the same net, and the two pins of the resistor have different nets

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

### Requirement: Failure of the simulator
When the simulator fails, the session SHALL move to the failed state with a readable error and keep the circuit.

#### Scenario: Worker killed
- **WHEN** the simulation worker is killed during a run
- **THEN** the state becomes failed, the error is not empty and a new simulation can be started

#### Scenario: Failure found by a command
- **WHEN** a running simulation is paused and the simulator fails while it handles the command
- **THEN** the command is accepted, the state is failed and one event reports the change of state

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

### Requirement: Responsive session
The session SHALL NOT block its caller for more than 250 ms when it stops a simulation, even if the simulator does not respond.

#### Scenario: Unresponsive worker
- **WHEN** a simulation is stopped while its worker is suspended
- **THEN** the command returns within 250 ms, the state is stopped and the worker no longer exists

### Requirement: Circuit editing
The session SHALL execute the editing commands and publish that the circuit changed.

#### Scenario: Edit during a run
- **WHEN** an element is moved, deleted or gets new parameters while the simulation is running or paused
- **THEN** the command is rejected with the code `simulation_active`

#### Scenario: Unknown element
- **WHEN** an editing command names an element that the circuit does not have
- **THEN** it is rejected with the code `unknown_element`

#### Scenario: Invalid value
- **WHEN** a component gets a parameter that it does not have or a value that it does not allow
- **THEN** the command is rejected with the code `invalid_component`

#### Scenario: Movement out of range
- **WHEN** a movement takes an element outside the range of the coordinates
- **THEN** it is rejected with the code `invalid_circuit`

#### Scenario: Deleted switch
- **WHEN** a switch is deleted
- **THEN** the simulation query no longer reports its position

#### Scenario: Nominal current of a component
- **WHEN** the nominal current of an LED changes from 20 mA to 40 mA and the LED carries the same current as before
- **THEN** its brightness is half of what it was

### Requirement: Signal samples
The session SHALL return the recent samples of the voltage of a net, in volts against the ground, or of the current of a component, in amperes. The samples SHALL cover the latest 5 seconds of simulated time, with at most 500 of them, in increasing order of time and ending with the latest value received. The query SHALL NOT change the circuit or the simulation.

#### Scenario: Current of the sample circuit
- **WHEN** the switch of the sample circuit is closed during a run
- **THEN** the samples of the LED current go from below 0.1 mA to 12.75 mA, within 1 %

#### Scenario: Voltage of a net
- **WHEN** the sample circuit runs with its switch open
- **THEN** the samples of the net of the positive pin of the source are 5 V, within 1 %

#### Scenario: Long run
- **WHEN** a run passes 5 seconds of simulated time
- **THEN** there are at most 500 samples, none is more than 5 seconds older than the latest one, and they span at least 4.9 seconds

#### Scenario: Signal chosen during a run
- **WHEN** a signal is queried for the first time after one second of a run
- **THEN** its samples start before the first 20 ms of the run

#### Scenario: Paused
- **WHEN** a simulation is paused
- **THEN** the samples can still be read and do not change

#### Scenario: Not simulating
- **WHEN** the simulation is stopped or failed
- **THEN** a known signal has no samples

#### Scenario: New run
- **WHEN** a simulation is started again
- **THEN** no sample of the previous run is returned

#### Scenario: UUID in another letter case
- **WHEN** a current is queried with the UUID of its component in upper case and the circuit has it in lower case
- **THEN** its samples are returned

#### Scenario: Unknown signal
- **WHEN** the query names a net or a component that the circuit does not have, the net of the ground, or a component that measures no current
- **THEN** the query reports that the signal does not exist, in any simulation state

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
