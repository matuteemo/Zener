# ui/components-and-editing Specification

## Purpose

Shows each component with its symbol, state and reference, and lets the user edit its values and operate switches, push buttons and potentiometers. The rest of the window is in [ui](../spec.md).

## Requirements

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

### Requirement: Light display
The canvas SHALL draw an LED unlit when its brightness is 0 and visibly lit with a non-neon warm color when its brightness is above 0, increasing in intensity as brightness approaches 1.

#### Scenario: Unlit and lit LED
- **WHEN** an LED is drawn with brightness 0, then 0.25, then 1
- **THEN** the rendered LED differs across all three levels

### Requirement: Component symbols
Every shipped component SHALL have its own symbol. Its leads SHALL end at the pins that its descriptor gives, in every rotation, and a preview SHALL match the placed component.

#### Scenario: Leads of every component
- **WHEN** each shipped component is drawn in its four rotations
- **THEN** a lead ends at the position of each of its pins

#### Scenario: Different symbols
- **WHEN** two different shipped components are drawn
- **THEN** their symbols are different

#### Scenario: Reference of a new component
- **WHEN** a capacitor, an inductor, a diode, a transistor, a push button, a potentiometer, an operational amplifier, an oscilloscope and a multimeter are placed in an empty circuit
- **THEN** their references start with `C`, `L`, `D`, `Q`, `S`, `RV`, `U`, `XSC` and `XMM`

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

### Requirement: Overload display
During and after a run, the canvas SHALL mark each component with an overload, in a way that does not depend only on color. The user SHALL be able to read the limit, its maximum and the highest value.

#### Scenario: Marked component
- **WHEN** the power of a resistor exceeds its rating
- **THEN** the resistor is marked and its text shows the power reached and the maximum

#### Scenario: New run
- **WHEN** another run starts
- **THEN** the marks of the previous one disappear

#### Scenario: Neutral text
- **WHEN** an overload is described
- **THEN** the text says that the maximum is exceeded and does not say that the part is destroyed

### Requirement: Part of a component
The parameter dialog SHALL show the number of the real part of a component and its limits, or say that it has no ratings.

#### Scenario: Component with a part
- **WHEN** the dialog of an operational amplifier opens
- **THEN** it shows `LM358` and a maximum supply of 32 V

#### Scenario: Generic component
- **WHEN** the dialog of the generic LED opens
- **THEN** it says that the component has no ratings

### Requirement: Symbols of the new parts
The instrumentation amplifier SHALL have a symbol that shows its two gain pins and its reference pin, and each colored LED SHALL be drawn and lit in its color. Their references SHALL start with `U` and `D`.

#### Scenario: Placed parts
- **WHEN** an instrumentation amplifier and a blue LED are placed in an empty circuit
- **THEN** their references are `U1` and `D1`

#### Scenario: Lit LED
- **WHEN** a blue LED carries its nominal current
- **THEN** its light is blue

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

### Requirement: Symbols of the supplies
Each supply with one pin SHALL be drawn as a circle with a single lead that ends at its pin. The DC supply SHALL show a line over three dots inside the circle, and the AC supply a sine wave. Both marks SHALL stay upright in every rotation, and only the lead SHALL turn. Their references SHALL start with `V`.

#### Scenario: Placed supplies
- **WHEN** a DC supply and an AC supply are placed in an empty circuit
- **THEN** their references are `V1` and `V2`, and their symbols are different from each other and from those of the sources with two pins

#### Scenario: Upright marks
- **WHEN** a DC supply is drawn with its lead pointing up
- **THEN** the line inside the circle is still over the three dots

### Requirement: Value of a supply
The canvas SHALL show the value of each supply with one pin outside its symbol and away from its lead, upright in every rotation. A DC supply SHALL show its voltage, with a `+` when it is above zero. An AC supply SHALL show its amplitude and its frequency. The reference SHALL also be shown, and the two texts SHALL NOT overlap in their automatic places.

#### Scenario: Both polarities
- **WHEN** the circuit has a DC supply of 12 V and another one of -12 V
- **THEN** the canvas shows `+12 V` next to the first and `-12 V` next to the second

#### Scenario: AC supply
- **WHEN** an AC supply has an amplitude of 1 V and a frequency of 100 Hz
- **THEN** the canvas shows `1 V 100 Hz` next to it

#### Scenario: Voltage of zero
- **WHEN** a DC supply has a voltage of 0 V
- **THEN** the canvas shows `0 V`, without a sign

#### Scenario: Value edited
- **WHEN** the user opens a DC supply with a double click, writes `-5` in `Voltage (V)` and accepts
- **THEN** one `set_parameters` command gives the voltage, and the canvas shows `-5 V`

#### Scenario: Rotated supply
- **WHEN** a DC supply is drawn in its four rotations
- **THEN** its value is horizontal and does not touch the symbol or the lead
