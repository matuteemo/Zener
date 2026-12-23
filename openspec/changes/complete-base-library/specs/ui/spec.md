# Spec Delta

## MODIFIED Requirements

### Requirement: Selection
A click on the body of a component SHALL select only that component, except that a plain click on a switch, a push button or a potentiometer while running or paused operates it instead. `Ctrl` + click on a component or wire SHALL toggle its selection. Dragging from an empty place SHALL select the elements completely inside the box (adding with `Ctrl`). Selected elements SHALL look different, and selection SHALL emit no command.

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
- **WHEN** the user presses `Escape` or clicks outside every component without `Ctrl`
- **THEN** nothing is selected

#### Scenario: Element that disappears
- **WHEN** the canvas receives a circuit without a selected element
- **THEN** that element is no longer selected

## ADDED Requirements

### Requirement: Component symbols
Every shipped component SHALL have its own symbol. Its leads SHALL end at the pins that its descriptor gives, in every rotation, and a preview SHALL match the placed component.

#### Scenario: Leads of every component
- **WHEN** each shipped component is drawn in its four rotations
- **THEN** a lead ends at the position of each of its pins

#### Scenario: Different symbols
- **WHEN** two different shipped components are drawn
- **THEN** their symbols are different

#### Scenario: Reference of a new component
- **WHEN** a capacitor, an inductor, a diode, a transistor, a push button, a potentiometer and an operational amplifier are placed in an empty circuit
- **THEN** their references start with `C`, `L`, `D`, `Q`, `S`, `RV` and `U`

### Requirement: Component menus
The window SHALL offer every shipped component in the menus *Sources*, *Passives*, *Switches* and *Semiconductors*. They SHALL be disabled while the simulation is running or paused.

#### Scenario: Every component offered
- **WHEN** the user opens the menus
- **THEN** each of the seventeen shipped components is in exactly one of them and choosing it starts its placement

### Requirement: Push button operation
While the simulation is running or paused, a push button SHALL be closed only while the user holds the left mouse button on its body. A selected push button SHALL also be closed while `Space` is held. A button held with both SHALL open with the last release.

#### Scenario: Press and release
- **WHEN** the user presses the mouse button on a push button and releases it, inside or outside its body
- **THEN** one `set_switch` command closes it and another one opens it

#### Scenario: Key held
- **WHEN** the user holds `Space` with a push button selected and the keyboard repeats the key
- **THEN** only one command closes it, and releasing the key opens it

#### Scenario: Focus lost
- **WHEN** the canvas loses the focus while a push button is held
- **THEN** a command opens it

### Requirement: Potentiometer operation
The canvas SHALL show the position of each wiper. While the simulation is running or paused, dragging a potentiometer along its body SHALL emit `set_wiper` commands that follow the mouse. The arrow keys SHALL move every selected potentiometer by 0.05 in any simulation state. The position SHALL stay between 0 and 1.

#### Scenario: Drag
- **WHEN** the user drags the wiper of a potentiometer from its center to its last pin during a run, in any rotation
- **THEN** the last command has the position 1 and the component does not move

#### Scenario: Keys
- **WHEN** a potentiometer at 0.5 is selected and the user presses the up arrow and then the down arrow twice
- **THEN** the commands have the positions 0.55, 0.5 and 0.45

#### Scenario: End of the travel
- **WHEN** a potentiometer at 1 is selected and the user presses the up arrow
- **THEN** no command is emitted

### Requirement: Labels of the values
The parameter dialog SHALL show a readable name for every parameter of the shipped components, with its unit when it has one.

#### Scenario: Every parameter labelled
- **WHEN** each shipped component with parameters is edited
- **THEN** no field shows the internal name of its parameter

### Requirement: Reference text
The user SHALL move the reference text of a component by dragging it, without moving the component. The text SHALL keep its place relative to the component when the component moves. A click on the text SHALL select its component, also over a wire or another component, but not over a pin, where it starts a wire. A double click on the text SHALL request the edition of its component.

#### Scenario: Text moved
- **WHEN** the simulation is stopped and the user drags the text `R1`
- **THEN** one `set_parameters` command gives its new `reference_offset`, and the component stays where it was

#### Scenario: Component with a moved text
- **WHEN** a component whose text was moved is dragged
- **THEN** its text moves with it

### Requirement: Reference edition
The parameter dialog SHALL let the user edit the reference of the component. It SHALL NOT accept a reference that is not a letter followed by letters or digits.

#### Scenario: New reference
- **WHEN** the user changes `R1` to `Rload` and accepts
- **THEN** the command has the reference `Rload`

#### Scenario: Repeated reference
- **WHEN** the user accepts a reference that another component has
- **THEN** the component keeps its reference and the window shows the error
