# Spec Delta

## ADDED Requirements

### Requirement: Moving with the mouse
Dragging the body of a component SHALL emit one command that moves the selection by a whole number of grid steps. If the component is not selected, it SHALL become the only selected element first. `Escape` SHALL cancel the drag.

#### Scenario: Selection
- **WHEN** `R1` and `R2` are selected and the user drags `R1` two grid steps to the right
- **THEN** one command is emitted, with both elements and an offset of (5080000, 0)

#### Scenario: Component that was not selected
- **WHEN** `R1` is selected and the user drags `R2`
- **THEN** only `R2` moves

#### Scenario: Preview
- **WHEN** the user is dragging a component
- **THEN** the canvas shows where it would be and no command is emitted until the button is released

#### Scenario: Drag without effect
- **WHEN** the drag ends at the grid position where it began, or the user presses `Escape` before the end
- **THEN** no command is emitted

### Requirement: Deleting with the keyboard
The `Delete` key SHALL emit one command with every selected element.

#### Scenario: Empty selection
- **WHEN** the user presses `Delete` and nothing is selected
- **THEN** no command is emitted

### Requirement: Editing parameters
A double click on the body of a component SHALL ask to edit it. The dialog SHALL show the name, unit and value of each of its parameters, and give a command with only the values that changed.

#### Scenario: Changed value
- **WHEN** the user changes the resistance from 1000 to 4700 and accepts
- **THEN** the command has only `resistance`, with 4700

#### Scenario: Text that is not a number
- **WHEN** a field has a text that is not a finite number
- **THEN** the dialog cannot be accepted

#### Scenario: Nothing to change
- **WHEN** the user cancels, or accepts without a change
- **THEN** there is no command

#### Scenario: Component without parameters
- **WHEN** the user double clicks a ground
- **THEN** no dialog is requested
