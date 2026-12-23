# Spec Delta

## MODIFIED Requirements

### Requirement: Selection
A click on the body of a component SHALL select only that component, except that a plain click on a switch while running or paused operates it instead. `Ctrl` + click on a component or wire SHALL toggle its selection. Dragging from an empty place SHALL select the elements completely inside the box (adding with `Ctrl`). Selected elements SHALL look different, and selection SHALL emit no command.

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
The signal graph SHALL plot one selected signal against time over a trailing 5-second window, showing SI engineering units (`n`, `µ`, `m`, base `V` or `A`) and mapping known samples proportionally inside the plot area. Signals whose total variation is at most `max(1e-6 * |v|, 1e-12)` SHALL be treated as constant and centered vertically without amplifying solver noise, and empty input SHALL render cleanly.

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
