# Spec Delta

## ADDED Requirements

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
