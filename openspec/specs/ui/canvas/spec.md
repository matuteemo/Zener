# ui/canvas Specification

## Purpose

Draws the circuit on a grid and lets the user place components, draw wires, and select, move, detach and delete elements with the mouse and the keyboard. The rest of the window is in [ui](../spec.md).

## Requirements

### Requirement: Actions become commands
The canvas SHALL emit a command for each finished action and SHALL NOT change the circuit that it shows. It shows a new circuit only when it receives one.

#### Scenario: Placement that is rejected
- **WHEN** the canvas emits a placement and receives no new circuit
- **THEN** it still shows the previous circuit

#### Scenario: Identity of a new element
- **WHEN** two elements are drawn
- **THEN** each command has its own UUID

### Requirement: Grid
Every coordinate that the canvas emits SHALL be a multiple of 2540000 nm, the closest one to the mouse.

#### Scenario: Click between grid points
- **WHEN** the user places a component with a click that is closer to (2540000, 0) than to any other grid point
- **THEN** the emitted position is (2540000, 0)

### Requirement: Component placement by mouse
The user SHALL place the chosen component with a click. The `R` key SHALL turn it 90 degrees clockwise before it is placed. `Escape` SHALL end the placement.

#### Scenario: Rotated placement
- **WHEN** the user chooses a resistor, presses `R` once and clicks
- **THEN** the emitted placement has a rotation of 90

#### Scenario: Full turn
- **WHEN** the user presses `R` four times and clicks
- **THEN** the emitted placement has a rotation of 0

#### Scenario: Automatic reference
- **WHEN** a resistor is placed in a circuit that has `r1` and `R3`
- **THEN** the emitted reference is `R2`, the first free number without regard to letter case

#### Scenario: Placement cancelled
- **WHEN** the user chooses a component, presses `Escape` and clicks
- **THEN** no command is emitted

### Requirement: Wire drawing
A click on a pin, or outside every component and wire, SHALL start a wire and each later click SHALL add a point. A click on a pin or on a wire of the circuit, a double click or `Enter` SHALL finish it.

#### Scenario: Wire between two pins
- **WHEN** the user clicks a pin and then another pin on the same horizontal line
- **THEN** one wire is emitted, with those two points

#### Scenario: Point that is not aligned
- **WHEN** the next click shares neither `x` nor `y` with the last point
- **THEN** the wire gets a corner, with the horizontal segment first, and no segment is diagonal

#### Scenario: End on another wire
- **WHEN** the user starts a wire at a pin and clicks on a wire of the circuit
- **THEN** one wire is emitted, and it ends at the clicked point

#### Scenario: Loose end
- **WHEN** the user finishes a wire with a double click where there is no pin
- **THEN** one wire is emitted, and its last point is the place of the double click, only once

#### Scenario: Repeated point
- **WHEN** the user clicks again on the last point of the wire
- **THEN** no segment of zero length is added

#### Scenario: Wire with a single point
- **WHEN** the user finishes a wire that has only its first point
- **THEN** no command is emitted

#### Scenario: Wire cancelled
- **WHEN** the user presses `Escape` while drawing a wire
- **THEN** no command is emitted and the next click starts another wire

#### Scenario: Start on a pin with a wire
- **WHEN** the user clicks a pin where a wire already ends and then clicks another pin
- **THEN** one wire is emitted between both pins, and the first click selects nothing

### Requirement: Circuit display
The canvas SHALL draw every component with a symbol for its type, its rotation and its reference, and every wire. The end of each pin SHALL be drawn at the position that the circuit gives.

#### Scenario: Rotated component
- **WHEN** the circuit has a resistor at the origin with a rotation of 90 degrees
- **THEN** its symbol joins its two pins, at (0, -5080000) and (0, 5080000)

#### Scenario: Preview
- **WHEN** the user moves the mouse with a component chosen or a wire started
- **THEN** the canvas shows where the element would be, without emitting a command

### Requirement: Net colors
Wires and pins of the same net SHALL have the same color. Two nets without ground SHALL NOT have the same color. Every net with a ground component SHALL have one color that no other net uses.

#### Scenario: Crossing without connection
- **WHEN** the circuit has two wires that cross and belong to different nets
- **THEN** they have different colors

#### Scenario: Many nets
- **WHEN** the circuit has 40 nets without ground
- **THEN** it shows 40 different colors

#### Scenario: Two grounds
- **WHEN** two nets that no wire joins have a ground component each
- **THEN** both have the ground color

### Requirement: Junction dots
The canvas SHALL draw a dot on a pin or a point of a wire when the number of directions in which wires leave it, plus the number of pins on it, is three or more. It SHALL also draw one on every pin that lies on a wire. The dot SHALL be filled and have the color of the net. It SHALL NOT draw a dot anywhere else.

#### Scenario: T junction
- **WHEN** a wire ends in the middle of a segment of another wire
- **THEN** there is a dot at that end

#### Scenario: Pin on a passing wire
- **WHEN** a pin lies in the middle of a segment
- **THEN** there is a dot on the pin

#### Scenario: Crossing
- **WHEN** two wires cross and neither has a point at the crossing
- **THEN** there is no dot

#### Scenario: Crossing with a point
- **WHEN** two wires cross and one of them has a point at the crossing
- **THEN** there is a dot

#### Scenario: Plain corner or end
- **WHEN** a wire turns or ends where nothing else is
- **THEN** there is no dot

#### Scenario: Wire on a single pin
- **WHEN** one wire ends on a pin
- **THEN** there is a filled dot on the pin, with the color of the wire

#### Scenario: Pin without a wire
- **WHEN** no wire touches a pin, or its only wire is detached from it
- **THEN** there is no dot on the pin

### Requirement: Selection
A click on the body of a component, or on a wire where there is no pin, SHALL select only that element, except that a plain click on a switch, a push button or a potentiometer while running or paused operates it instead. `Ctrl` + click on a component or wire SHALL toggle its selection. Dragging from an empty place SHALL select the elements completely inside the box (adding with `Ctrl`). Selected elements SHALL look different, and selection SHALL emit no command.

#### Scenario: Click on a component
- **WHEN** `R1` is selected and the user clicks the body of `R2`
- **THEN** only `R2` is selected and no wire is started

#### Scenario: Several elements one by one
- **WHEN** the user holds `Ctrl` and clicks `R1`, `R2` and `R1` again
- **THEN** only `R2` is selected

#### Scenario: Box
- **WHEN** the user drags a box, in any direction, that contains `R1` and only a part of `R2`
- **THEN** only `R1` is selected and no wire is started

#### Scenario: Selection cleared
- **WHEN** the user presses `Escape` or clicks outside every component and wire without `Ctrl`
- **THEN** nothing is selected

#### Scenario: Element that disappears
- **WHEN** the canvas receives a circuit without a selected element
- **THEN** that element is no longer selected

#### Scenario: Click on a wire
- **WHEN** `R1` is selected and the user clicks a wire where there is no pin
- **THEN** only that wire is selected and no wire is started

### Requirement: View
The wheel SHALL zoom between 25 % and 400 % of the initial scale and keep the point under the mouse in its place. Dragging with the middle button SHALL move the view. Neither SHALL emit a command.

#### Scenario: Zoom
- **WHEN** the user turns the wheel over a point
- **THEN** the distance between two grid points changes on the screen and the point under the mouse does not move

#### Scenario: Movement
- **WHEN** the user drags with the middle button
- **THEN** the drawing moves the same distance as the mouse

#### Scenario: Placement after both
- **WHEN** the user zooms, moves the view and clicks to place a component
- **THEN** it is placed at the grid point that is under the mouse

### Requirement: Moving with the mouse
Dragging the body of a component, or a wire where there is no pin, SHALL emit one command that moves the selection by a whole number of grid steps. If that element is not selected, it SHALL become the only selected element first. `Escape` SHALL cancel the drag.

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

#### Scenario: Wire
- **WHEN** nothing is selected and the user drags the middle of a wire two grid steps down
- **THEN** one command is emitted, with only that wire and an offset of (0, 5080000)

### Requirement: Detaching a wire end
When a wire is the only selected element, dragging one of its ends SHALL emit one command that moves that end to the grid point where the button is released. This SHALL take precedence over the other drags, also when the end is on a pin. While dragging, the canvas SHALL show the wire reaching the mouse without diagonal segments. `Escape` SHALL cancel the drag.

#### Scenario: End on a pin
- **WHEN** the user clicks a wire that joins `R1` and `R2` and drags its end on `R2` to an empty place
- **THEN** one `move_wire_end` command is emitted, with that wire, that end and the grid point of the release

#### Scenario: Several wires on the pin
- **WHEN** two wires end on a pin, only one is selected and the user drags from the pin
- **THEN** the command names the selected wire

#### Scenario: Wire that is not the only selected element
- **WHEN** the user drags from a pin where a wire ends, and that wire is not selected or is selected with other elements
- **THEN** no `move_wire_end` command is emitted

#### Scenario: Drag without effect
- **WHEN** the drag ends where it began or on the other end of the wire, or the user presses `Escape` before the end
- **THEN** no command is emitted

#### Scenario: Simulation in progress
- **WHEN** the simulation is running or paused and the user drags the end of a selected wire
- **THEN** no command is emitted

### Requirement: Deleting with the keyboard
The `Delete` key SHALL emit one command with every selected element.

#### Scenario: Empty selection
- **WHEN** the user presses `Delete` and nothing is selected
- **THEN** no command is emitted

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
