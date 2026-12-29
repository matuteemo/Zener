# ui Specification

## Purpose

Shows the circuit on a canvas where the user places components, draws wires and selects elements with the mouse, manages the component library and help window, plots signals and operates instruments, turning actions into commands.

## Related Sections

To keep every document concise and under 500 lines, detailed requirements are organized into linked specs, one folder for each section:

- [Canvas](canvas/spec.md) — Command emission, grid snapping, placement, wire drawing, display, net colors, junctions, selection, view navigation, moving and deletion.
- [Components and editing](components-and-editing/spec.md) — Component symbols, parameter and reference editing, switches, LEDs, push buttons and potentiometers.
- [Plots](plots/spec.md) — Signal graph rendering, engineering units and signal comparison selector.
- [Instruments](instruments/spec.md) — Oscilloscope and multimeter panels, cursors and spectrum display.
- [Project](project/spec.md) — Undo and redo controls, project controls, recent projects, title and questions about unsaved or outside changes.

## Requirements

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

### Requirement: Component library panel
The window SHALL offer all twenty-seven shipped components in a dockable library panel docked on the left by default, grouped under *Sources*, *Passives*, *Switches*, *Semiconductors* and *Instruments* with distinct symbol icons and names. The panel SHALL be closable, movable, floatable and toggleable from the header. Clicking an entry SHALL start placement, and all entries SHALL be disabled while simulating.

#### Scenario: Every component offered
- **WHEN** the window opens with the default layout
- **THEN** the component library panel is visible on the left side and contains all twenty-seven shipped components across the five categories, each with a non-empty icon matching its canvas symbol

#### Scenario: Close and reopen from header toggle
- **WHEN** the user closes the component library panel and triggers the library toggle control
- **THEN** the panel becomes visible again in its previous dock position or floating state

#### Scenario: Disabled during active simulation
- **WHEN** the simulation enters the running or paused state
- **THEN** every component entry in the library panel is disabled

#### Scenario: Click starts placement
- **WHEN** the simulation is stopped and the user selects a component in the library panel and clicks the canvas
- **THEN** one placement command is emitted for that component at the clicked grid point

### Requirement: Component library search
The component library panel SHALL provide a text search input that filters entries by case-insensitive substring match against their display name. Categories with no matching entries SHALL be hidden while a filter is active. Clearing the search input SHALL restore all five categories and all twenty-five components.

#### Scenario: Partial case-insensitive match
- **WHEN** the user types `res` in the search input
- **THEN** `Resistor` remains visible under *Passives* and categories without matching components are hidden

#### Scenario: No matching components
- **WHEN** the user types text that matches no component name
- **THEN** no component entries or categories are shown

#### Scenario: Search cleared
- **WHEN** the user clears the search input after filtering
- **THEN** all five categories and all twenty-five components are visible again

### Requirement: Component drag and drop
While the simulation is stopped, dragging a component from the library panel onto the canvas SHALL show a placement preview snapped to the closest grid point and, on drop, emit one placement command at that grid point with rotation 0 and an automatic reference. Drops outside the canvas or while the simulation is running or paused SHALL emit no command.

#### Scenario: Drag onto canvas
- **WHEN** the simulation is stopped and the user drags a resistor from the library panel and drops it near a grid point on the canvas
- **THEN** one `place_component` command is emitted for `resistor` at that grid point with rotation 0

#### Scenario: Preview while hovering over canvas
- **WHEN** the user drags a component over the canvas before releasing it
- **THEN** the canvas shows a preview snapped to the closest grid point without emitting a command

#### Scenario: Drop rejected during active simulation
- **WHEN** the simulation is running or paused and a component drag payload is dropped onto the canvas
- **THEN** no placement command is emitted

### Requirement: Header controls and icons
The window header SHALL NOT display top-level component category menus. It SHALL present the library toggle, *Play*, *Pause*, *Stop*, *Clear* and help (`?`) controls as icon-only toolbar buttons with distinct non-neon icons, showing each control's name as a tooltip on hover while preserving its accessible name.

#### Scenario: Icon-only controls with tooltips
- **WHEN** the user inspects the header toolbar
- **THEN** the library toggle, *Play*, *Pause*, *Stop*, *Clear* and help controls each have an icon, a readable hover tooltip and no visible button text beside the icon

#### Scenario: No component category menus in header
- **WHEN** the window opens
- **THEN** the header menu bar contains no `Sources`, `Passives`, `Switches`, `Semiconductors` or `Instruments` menus

### Requirement: Help window
The window SHALL NOT show the mouse-and-keyboard reference as a permanent side dock. Instead, a `?` icon button in the top-right corner of the header SHALL open a separate non-modal help window displaying the mouse and keyboard usage text. Triggering `?` while the help window is already open SHALL raise the existing window instead of opening a second one.

#### Scenario: Canvas space freed on startup
- **WHEN** the window opens
- **THEN** the mouse-and-keyboard help text is not docked on the right side of the canvas

#### Scenario: Open non-modal help window
- **WHEN** the user triggers the `?` button in the top-right corner
- **THEN** a separate non-modal help window appears with the mouse and keyboard usage text and leaves the canvas interactive

#### Scenario: Re-trigger raises existing help window
- **WHEN** the help window is already open and the user triggers `?` again
- **THEN** only one help window exists and it is brought forward

### Requirement: Layout state persistence
The window SHALL save and restore dock and toolbar layout state (dock area, floating state, size and visibility of the component library and signal panels) across sessions. Missing or invalid stored state SHALL leave the default layout intact without error. Automated tests and non-default callers SHALL be able to isolate or redirect stored state away from the user's configuration.

#### Scenario: Dock moved and hidden then restored
- **WHEN** the user moves the component library dock to the right area, closes it, saves state and creates a new window restoring that state
- **THEN** the new window restores the library dock in the right area and hidden

#### Scenario: Missing or corrupt saved state
- **WHEN** a window starts with empty or invalid saved layout state
- **THEN** it opens cleanly with the component library visible on the left and the signal panel on the bottom

### Requirement: Probe controls
The window SHALL offer one control to place a voltage probe and another to place a current probe, each with its own icon and a readable name. Both SHALL be enabled in any state of the simulation.

#### Scenario: Placement from the window
- **WHEN** the user chooses the voltage probe and clicks a wire
- **THEN** the circuit has one more probe, on that wire

#### Scenario: Enabled during a run
- **WHEN** the simulation is running or paused
- **THEN** both controls are enabled and the entries of the component library are not

### Requirement: Window kept after a probe changes
Placing, moving, labeling or deleting a probe during a run SHALL keep the signals chosen for the main graph, the open panels and their settings.

#### Scenario: Probe moved with a graph and a panel open
- **WHEN** a probe is moved during a run while the main graph shows a signal and an oscilloscope panel is open
- **THEN** the graph keeps its signal, with its trace, and the panel stays open
