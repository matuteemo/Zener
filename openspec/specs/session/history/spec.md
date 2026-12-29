# session/history Specification

## Purpose

Lets the clients of a session revert and repeat the changes of the circuit through one shared history.

## Requirements

### Requirement: Undo and redo
The command `undo` SHALL return the circuit to its state before the last change, and `redo` SHALL repeat the last change that was undone. Both SHALL publish that the circuit changed.

#### Scenario: Deleted component
- **WHEN** a resistor is deleted while an oscilloscope observes its current, and the deletion is undone
- **THEN** the circuit is equal to the one before the deletion, with the source of that channel

#### Scenario: Undo and redo
- **WHEN** three changes are made, undone and redone
- **THEN** the circuit goes through the same states and ends equal to the one after the third change

#### Scenario: Change after an undo
- **WHEN** a change is undone and another one is made
- **THEN** the undone change cannot be redone

#### Scenario: Nothing left
- **WHEN** `undo` or `redo` is executed without a change to undo or to redo
- **THEN** it is rejected with the code `nothing_to_undo` or `nothing_to_redo`

### Requirement: Changes in the history
Every command that changes the circuit SHALL add one step, whatever its number of elements. Rejected commands, commands without effect, simulation controls, switches and wipers SHALL add none.

#### Scenario: Whole circuit deleted
- **WHEN** one command deletes every element and one `undo` is executed
- **THEN** the whole circuit is back

#### Scenario: Switch closed after a change
- **WHEN** a component is moved, a switch is closed and one `undo` is executed
- **THEN** the component is back in its place and the switch is still closed

### Requirement: Settings of an instrument in the history
Consecutive changes of the settings of the same instrument SHALL be one step. When they return the settings to those before the step, the step SHALL be removed.

#### Scenario: Knob turned several times
- **WHEN** a wire is added, the same oscilloscope is configured three times and one `undo` is executed
- **THEN** the oscilloscope has the settings that it had before the three changes and the wire is still there

#### Scenario: Knob turned and returned
- **WHEN** a wire is added, an oscilloscope is configured and then configured again as it was, and one `undo` is executed
- **THEN** the wire is removed

### Requirement: Positions of restored components
A switch or a potentiometer that comes back with `undo` or `redo` SHALL have the position that it had when it was removed.

#### Scenario: Deleted potentiometer
- **WHEN** a potentiometer with its wiper at 0.25 is deleted and the deletion is undone
- **THEN** its wiper is at 0.25

### Requirement: History during a run
The commands `undo` and `redo` SHALL be rejected with the code `simulation_active` while the simulation is running or paused. The changes accepted during a run SHALL be in the history when it stops.

#### Scenario: Probe placed during a run
- **WHEN** a probe is placed during a run, `undo` is executed, the simulation is stopped and `undo` is executed again
- **THEN** the first `undo` is rejected and the second one removes the probe

### Requirement: Limited history
The session SHALL keep the last 100 steps and discard the oldest ones.

#### Scenario: More steps than the limit
- **WHEN** 101 changes are made and `undo` is executed until it is rejected
- **THEN** 100 changes are undone
