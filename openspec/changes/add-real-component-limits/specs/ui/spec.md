# Spec Delta

## MODIFIED Requirements

### Requirement: Component library panel
The window SHALL offer all twenty-five shipped components in a dockable library panel docked on the left by default, grouped under *Sources*, *Passives*, *Switches*, *Semiconductors* and *Instruments* with distinct symbol icons and names. The panel SHALL be closable, movable, floatable and toggleable from the header. Clicking an entry SHALL start placement, and all entries SHALL be disabled while simulating.

#### Scenario: Every component offered
- **WHEN** the window opens with the default layout
- **THEN** the component library panel is visible on the left side and contains all twenty-five shipped components across the five categories, each with a non-empty icon matching its canvas symbol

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
