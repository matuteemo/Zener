# ui Specification

## Purpose

Shows the circuit on a canvas where the user places components, draws wires and selects elements with the mouse, and turns those actions into commands.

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
A click outside the body of a component SHALL start a wire and each later click SHALL add a point. A click on a pin or on a wire of the circuit, a double click or `Enter` SHALL finish it.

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
The canvas SHALL draw a dot on a pin or a point of a wire when the number of directions in which wires leave it, plus the number of pins on it, is three or more. It SHALL NOT draw a dot anywhere else.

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
- **WHEN** a wire turns where nothing else is, or ends on a single pin
- **THEN** there is no dot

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

### Requirement: Switch display and operation
The canvas SHALL draw an open switch and a closed switch differently. Pressing `Space` while one or more switches are selected SHALL emit a `set_switch` command toggling each selected switch in any simulation state. While the simulation is running or paused, a plain click on the body of a switch SHALL emit a `set_switch` command with the opposite state, and circuit-editing gestures on the canvas SHALL emit no editing commands.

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

### Requirement: Light display
The canvas SHALL draw an LED unlit when its brightness is 0 and visibly lit with a non-neon warm color when its brightness is above 0, increasing in intensity as brightness approaches 1.

#### Scenario: Unlit and lit LED
- **WHEN** an LED is drawn with brightness 0, then 0.25, then 1
- **THEN** the rendered LED differs across all three levels

### Requirement: Signal graph
The signal graph SHALL plot one selected signal, and optionally a second one to compare it with, against time over a trailing 5-second window, showing SI engineering units (`n`, `µ`, `m`, base `V` or `A`) and mapping known samples proportionally inside the plot area. Signals whose total variation is at most `max(1e-6 * |v|, 1e-12)` SHALL be treated as constant and centered vertically without amplifying solver noise, and empty input SHALL render cleanly.

#### Scenario: Known samples
- **WHEN** the graph receives samples rising from 0 to 12.75 mA between 0 s and 4 s
- **THEN** the plotted point at 4 s lies to the right of and above the plotted point at 0 s, and pixels along the trace are drawn inside the plot area

#### Scenario: Constant signal
- **WHEN** the graph receives samples that all have the value 5 V
- **THEN** every sample maps to the vertical center of the plot area and the trace renders without error

#### Scenario: Nearly constant signal
- **WHEN** the graph receives samples around 1.43388 V varying by 1e-9 V
- **THEN** every sample stays near the vertical center instead of spanning the full height of the plot area

#### Scenario: No samples
- **WHEN** the graph receives no samples
- **THEN** it renders an empty state without error

#### Scenario: Two signals with the same unit
- **WHEN** the graph shows an input of 1 V and an output of 4 V
- **THEN** both use the same time axis and the same scale, and each trace has its own color and its latest value

#### Scenario: Overlapping signals
- **WHEN** both traces have the same shape and place
- **THEN** the second one is dashed, so both are visible

#### Scenario: Long name
- **WHEN** the name of a signal does not fit beside its latest value
- **THEN** the name is shortened and the value stays readable

#### Scenario: Two signals with different units
- **WHEN** the graph shows a voltage and a current
- **THEN** each one uses its own scale, with the axis of the second one on the right

#### Scenario: Comparison removed
- **WHEN** the second signal is removed
- **THEN** the graph is the same as before it was added

### Requirement: Simulation window
The main window SHALL drive every circuit edit, clear action, switch toggle and simulation control (*Play*, *Pause*, *Stop*) strictly through the session interface. It SHALL advance the session periodically while active, show simulation state, speed and errors, list non-ground connected net voltages and non-ground component currents in the signal selector, and plot the selected signal frozen on pause and cleared on stop or restart.

#### Scenario: Play, pause, resume and stop
- **WHEN** the user triggers *Play* while stopped, then *Pause*, then *Play* while paused, and then *Stop*
- **THEN** the window executes `start_simulation`, `pause_simulation`, `resume_simulation` and `stop_simulation` in that order

#### Scenario: Play after a failure
- **WHEN** the simulation is in the failed state and the user triggers *Play*
- **THEN** the window executes `start_simulation`

#### Scenario: Clear circuit through session
- **WHEN** the user triggers *Clear* on a non-empty circuit while stopped
- **THEN** the window executes one `delete_elements` command containing every component and wire of the circuit

#### Scenario: Rejected command error
- **WHEN** the session rejects a command with an error message
- **THEN** the window displays that message without altering the circuit locally

#### Scenario: Signal selector contents
- **WHEN** the sample circuit is loaded
- **THEN** the signal selector offers `None`, the voltages of all connected non-ground nets, and the currents of `V1`, `S1`, `R1` and `D1`, without offering ground current

#### Scenario: Selected net preserved when an earlier component is deleted
- **WHEN** a net voltage is selected and an earlier component outside that net is deleted while stopped
- **THEN** the selector keeps that net selected and queries its new net index

#### Scenario: Space operates a selected switch after choosing a signal
- **WHEN** a switch is selected, the user chooses a signal in the selector and then presses `Space`
- **THEN** keyboard focus is on the canvas and one `set_switch` command is emitted for that switch

#### Scenario: Graph frozen on pause and cleared on stop
- **WHEN** a running simulation with a selected signal is paused and later stopped
- **THEN** the graph keeps displaying the captured samples while paused and shows no samples once stopped

#### Scenario: Worker failure during a pause
- **WHEN** a paused simulation fails in the worker and a periodic tick runs
- **THEN** the window advances the session, updates to the failed state and displays the error

#### Scenario: Live run from Play to plotted current
- **WHEN** the window runs the sample circuit through the real session and worker, selects `I(D1)`, triggers *Play* and closes `S1`
- **THEN** the graph receives samples for `D1` reaching 12.75 mA within 1 %

#### Scenario: Missing startup files reported
- **WHEN** the library directory, sample circuit file or worker executable is missing at startup
- **THEN** the application reports a readable error naming the failure instead of failing silently

### Requirement: Comparison selector
The main window SHALL offer in *Compare with* the same signals as the signal selector, and plot the chosen one together with the main signal. It SHALL be disabled while no main signal is chosen. A compared signal SHALL follow the rules of the main one on pause, on stop and when the circuit changes.

#### Scenario: Input and output of an amplifier
- **WHEN** the user chooses the input as the signal and the output in *Compare with* during a run
- **THEN** the graph shows both signals

#### Scenario: No main signal
- **WHEN** the user chooses `None` as the main signal
- **THEN** *Compare with* is disabled and changes to `None`, and the graph shows no signal

#### Scenario: Stop
- **WHEN** a run with two chosen signals is stopped
- **THEN** the graph is empty and both signals stay chosen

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

### Requirement: Component menus
The window SHALL offer every shipped component in the menus *Sources*, *Passives*, *Switches*, *Semiconductors* and *Instruments*. They SHALL be disabled while the simulation is running or paused.

#### Scenario: Every component offered
- **WHEN** the user opens the menus
- **THEN** each of the nineteen shipped components is in exactly one of them and choosing it starts its placement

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

### Requirement: Instrument panels
A double click on an instrument SHALL open its panel in any simulation state. Each instrument SHALL have its own panel, several SHALL be able to be open at once, and every change of a setting SHALL be a command.

#### Scenario: Two instruments
- **WHEN** the user double clicks an oscilloscope and a multimeter during a run
- **THEN** both panels are open and show live values

#### Scenario: Instrument deleted
- **WHEN** an instrument with an open panel is deleted
- **THEN** its panel closes

#### Scenario: Rejected setting
- **WHEN** the session rejects a setting
- **THEN** the panel shows the error and the previous value

### Requirement: Oscilloscope panel
The panel SHALL show both channels on a grid with ten horizontal divisions and the chosen number of vertical ones, the place of the trigger and the metrics of each channel, with its minimum and maximum. It SHALL offer every setting of the oscilloscope.

#### Scenario: Volts per division
- **WHEN** a signal of 4 V from peak to peak is shown with 1 V per division, and then with 2 V per division
- **THEN** it covers four divisions, and then two

#### Scenario: Source list
- **WHEN** the user opens the source of a channel
- **THEN** it offers its wired pin and the same nets and currents as the signal selector

#### Scenario: Rate for the next run
- **WHEN** the chosen sample rate is higher than the effective one
- **THEN** the panel shows both and says that the rate needs a new run and can slow it

#### Scenario: Incomplete view
- **WHEN** the view is incomplete or has no trigger
- **THEN** the panel says so

### Requirement: Cursors
The oscilloscope panel SHALL offer two time cursors and two value cursors that the user drags, and show the difference between them. Moving a cursor SHALL NOT emit a command. The time cursors SHALL keep their place on the screen while the simulation runs.

#### Scenario: One cycle
- **WHEN** the time cursors are one cycle of a 1 kHz sine apart
- **THEN** the panel shows 1 ms and 1 kHz

### Requirement: Spectrum display
The oscilloscope panel SHALL be able to show the spectrum of its channels, with the frequency and amplitude of the highest peak. It SHALL offer the number of points, and show the resolution and the duration of signal that it needs.

#### Scenario: Peak
- **WHEN** a sine of 1 V and 1 kHz is observed and the spectrum is shown
- **THEN** the panel shows a peak of 1 V at 1 kHz

#### Scenario: Number of points
- **WHEN** the user chooses 262144 points at 50 kS/s
- **THEN** the panel shows a resolution of 0.19 Hz and 5.2 s of signal, and says how many points are in use while the capture fills

### Requirement: Multimeter panel
The panel SHALL offer the functions voltage, current and resistance, the DC, AC or total value of the first two, the source, the sample rate and the bandwidth.

#### Scenario: Function changed during a run
- **WHEN** the user changes from voltage to resistance during a run
- **THEN** the panel shows ohms without restarting the simulation

#### Scenario: No valid resistance
- **WHEN** the reading is over range or the circuit is powered
- **THEN** the panel says which of both it is and shows no number
