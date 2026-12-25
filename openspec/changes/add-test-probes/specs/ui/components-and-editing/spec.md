# Spec Delta

## MODIFIED Requirements

### Requirement: Switch display and operation
The canvas SHALL draw an open switch and a closed switch differently. Pressing `Space` while one or more switches are selected SHALL emit a `set_switch` command toggling each selected switch in any simulation state. While the simulation is running or paused, a plain click on the body of a switch SHALL emit a `set_switch` command with the opposite state, and circuit-editing gestures on the canvas SHALL emit no editing commands, except for the ones on probes.

#### Scenario: Open and closed symbol
- **WHEN** a switch is shown open and then shown closed
- **THEN** its rendered symbol changes between the two states

#### Scenario: Click on a switch during a run
- **WHEN** the simulation is running and the user clicks the body of an open switch
- **THEN** one `set_switch` command is emitted for that switch with `closed` equal to true, and no wire is started

#### Scenario: Toggle with Space before a run
- **WHEN** the simulation is stopped, a closed switch is selected and the user presses `Space`
- **THEN** one `set_switch` command is emitted for that switch with `closed` equal to false

#### Scenario: Editing blocked while simulating
- **WHEN** the simulation is running and the user drags a component, presses `Delete` or double clicks a resistor
- **THEN** no move, delete or parameter-edit action is emitted

#### Scenario: Delete during a run with a mixed selection
- **WHEN** the simulation is running, a resistor and a probe are selected and the user presses `Delete`
- **THEN** one `delete_elements` command is emitted, with only the probe

## ADDED Requirements

### Requirement: Probe display
The canvas SHALL draw each probe with its name, over components and wires. The two kinds SHALL have different shapes, and a current probe SHALL show with an arrow the direction of a positive current. A voltage probe SHALL have the color of its net, and one without a net SHALL look different.

#### Scenario: Two kinds
- **WHEN** a voltage probe and a current probe are drawn
- **THEN** their shapes are different and each one shows its name

#### Scenario: Direction
- **WHEN** a current probe moves from the pin `1` to the pin `2` of a resistor
- **THEN** its arrow points into the resistor in both places

#### Scenario: Loose voltage probe
- **WHEN** a voltage probe touches no pin and no wire
- **THEN** it is drawn in a different way from one that has a net

### Requirement: Probe label edition
A double click on a probe SHALL ask for its label, in any state of the simulation, and emit one `set_probe_label` command when it changes.

#### Scenario: New label during a run
- **WHEN** the simulation is running and the user double clicks `TP1`, writes `V_out` and accepts
- **THEN** one `set_probe_label` command is emitted with `V_out`

#### Scenario: Rejected label
- **WHEN** the user accepts a label that names another probe
- **THEN** the probe keeps its name and the window shows the error

#### Scenario: Without a change
- **WHEN** the user cancels, or accepts the same label
- **THEN** no command is emitted
