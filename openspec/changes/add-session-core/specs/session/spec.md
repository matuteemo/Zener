# Spec Delta

## Purpose

Single entry point to a Zener project for the interface, agents and tests: it executes commands, answers queries, publishes events and controls the live simulation.

## ADDED Requirements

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
The session SHALL return the state, the speed as a percentage of real time, the last error, the position of every switch and the brightness of every light.

#### Scenario: Paused
- **WHEN** a simulation with its LED lit is paused
- **THEN** the speed is 0 and the LED keeps its brightness

#### Scenario: Not simulating
- **WHEN** the simulation is stopped or failed
- **THEN** the speed and every brightness are 0

### Requirement: Failure of the simulator
When the simulator fails, the session SHALL move to the failed state with a readable error and keep the circuit.

#### Scenario: Worker killed
- **WHEN** the simulation worker is killed during a run
- **THEN** the state becomes failed, the error is not empty and a new simulation can be started

### Requirement: Events
The session SHALL notify its subscribers when the circuit, the simulation state or a switch changes. Events SHALL be delivered on the thread that calls the session, after the change is visible to queries.

#### Scenario: State queried from an event
- **WHEN** a subscriber queries the session while it handles the event of a started simulation
- **THEN** the state is running

#### Scenario: End of a subscription
- **WHEN** a subscriber ends its subscription
- **THEN** it receives no further events

### Requirement: Responsive session
The session SHALL NOT block its caller for more than 250 ms when it stops a simulation, even if the simulator does not respond.

#### Scenario: Unresponsive worker
- **WHEN** a simulation is stopped while its worker is suspended
- **THEN** the command returns within 250 ms, the state is stopped and the worker no longer exists
