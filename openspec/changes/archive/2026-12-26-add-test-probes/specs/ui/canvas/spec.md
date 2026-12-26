# Spec Delta

## ADDED Requirements

### Requirement: Placing a probe
With a voltage probe chosen, a click SHALL emit one `place_probe` command at the closest grid point. With a current probe chosen, a click SHALL emit it only on a pin of a component whose current can be measured. Its reference SHALL be `TP` and the first number that gives a name that no probe shows. `Escape` SHALL end the placement.

#### Scenario: Voltage probe on a wire during a run
- **WHEN** the simulation is running and the user clicks a wire with a voltage probe chosen
- **THEN** one `place_probe` command is emitted with the grid point of the click

#### Scenario: Current probe on a pin
- **WHEN** the user clicks the pin `2` of `R1` with a current probe chosen
- **THEN** one `place_probe` command is emitted with `R1` and its pin `2` as the target

#### Scenario: Two pins at the same place
- **WHEN** the clicked pin is shared by `R1` and `R2`, without a wire, and the click is closer to the body of `R2`
- **THEN** the target is the pin of `R2`

#### Scenario: Pin without a measurable current
- **WHEN** the user clicks the pin of a transistor, or a place without a pin, with a current probe chosen
- **THEN** no command is emitted, and the window says that the current probe needs a pin of a component with two pins

#### Scenario: Automatic reference
- **WHEN** a probe is placed in a circuit whose only probe is `TP1`
- **THEN** its reference is `TP2`

### Requirement: Selecting and moving a probe
A click on a probe SHALL select it, before what is under it. Dragging a probe alone SHALL emit one `move_probe` command, in any state of the simulation. A current probe SHALL only be dropped on a pin whose current can be measured. `Escape` SHALL cancel the drag.

#### Scenario: Probe over a wire
- **WHEN** the user clicks a probe that is on a wire
- **THEN** only the probe is selected

#### Scenario: Voltage probe dragged during a run
- **WHEN** the simulation is running and the user drags a voltage probe to another wire
- **THEN** one `move_probe` command is emitted with the grid point of the release

#### Scenario: Current probe dropped outside a pin
- **WHEN** the user drags a current probe and releases it where there is no valid pin
- **THEN** no command is emitted and the probe is drawn in its previous place

#### Scenario: Probe and component selected
- **WHEN** the simulation is stopped, `R1` and a voltage probe are selected and the user drags `R1`
- **THEN** one `move_elements` command is emitted with both
