# Spec Delta

## REMOVED Requirements

### Requirement: Component menus
**Reason**: Replaced by the dockable, searchable component library panel so the header stays compact and uncluttered.
**Migration**: Users place all nineteen shipped components from the component library panel (click or drag-and-drop) instead of top-level header menus.

## ADDED Requirements

### Requirement: Component library panel
The window SHALL offer all nineteen shipped components in a dockable library panel docked on the left by default, grouped under *Sources*, *Passives*, *Switches*, *Semiconductors* and *Instruments* with distinct symbol icons and names. The panel SHALL be closable, movable, floatable and toggleable from the header. Clicking an entry SHALL start placement, and all entries SHALL be disabled while simulating.

#### Scenario: Every component offered
- **WHEN** the window opens with the default layout
- **THEN** the component library panel is visible on the left side and contains all nineteen shipped components across the five categories, each with a non-empty icon matching its canvas symbol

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
The component library panel SHALL provide a text search input that filters entries by case-insensitive substring match against their display name. Categories with no matching entries SHALL be hidden while a filter is active. Clearing the search input SHALL restore all five categories and all nineteen components.

#### Scenario: Partial case-insensitive match
- **WHEN** the user types `res` in the search input
- **THEN** `Resistor` remains visible under *Passives* and categories without matching components are hidden

#### Scenario: No matching components
- **WHEN** the user types text that matches no component name
- **THEN** no component entries or categories are shown

#### Scenario: Search cleared
- **WHEN** the user clears the search input after filtering
- **THEN** all five categories and all nineteen components are visible again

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
