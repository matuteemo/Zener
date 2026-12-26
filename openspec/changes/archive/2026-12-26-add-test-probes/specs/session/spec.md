# Spec Delta

## MODIFIED Requirements

### Requirement: Circuit locked while simulating
Commands that edit the circuit SHALL be rejected while the simulation is running or paused, except for the settings of the instruments and the commands that name only probes.

#### Scenario: Edit during a run
- **WHEN** a component is placed while the simulation is running
- **THEN** the command is rejected with the code `simulation_active`

#### Scenario: Settings during a run
- **WHEN** the volts per division of an oscilloscope change while the simulation is running
- **THEN** the command is accepted and the simulation continues

#### Scenario: Probe during a run
- **WHEN** a probe is placed, moved, labeled and deleted while the simulation is running
- **THEN** the four commands are accepted, each one publishes that the circuit changed, and the simulation continues

#### Scenario: Probe together with a component during a run
- **WHEN** a command deletes or moves a probe and a resistor while the simulation is running
- **THEN** it is rejected with the code `simulation_active` and nothing changes

## ADDED Requirements

### Requirement: Probe as a source
The settings SHALL be able to choose a probe as the source of a channel. A voltage probe SHALL give the voltage of its net against ground, and a current probe the current that enters the component through its pin. Neither SHALL load the circuit.

#### Scenario: Voltage probe
- **WHEN** a channel chooses a voltage probe on a net at 5 V behind 1 MOhm
- **THEN** it reads 5 V, within 1 %

#### Scenario: Sign of a current probe
- **WHEN** 5 mA enter `R1` through its pin `1` and a multimeter reads a current probe on each pin of `R1`
- **THEN** it reads 5 mA on the pin `1` and -5 mA on the pin `2`, within 1 %

#### Scenario: Voltage probe on the ground
- **WHEN** a channel chooses a voltage probe on the net of the ground
- **THEN** it reads 0 V

### Requirement: Rejected probe source
A command SHALL be rejected with the code `invalid_setting` when a channel names a probe that does not exist, names a probe and another source at once, or, in a multimeter, names a voltage probe for the current function, a current probe for the voltage function or any probe for the resistance function.

#### Scenario: Probe of another quantity
- **WHEN** a multimeter with the voltage function chooses a current probe
- **THEN** the command is rejected and the settings do not change

#### Scenario: Two sources
- **WHEN** a channel names a probe and the net of a pin
- **THEN** the command is rejected and the settings do not change

### Requirement: Probe without a reading
A channel whose voltage probe is on no net, or on a net without pins, SHALL have no samples, and a multimeter in the same case SHALL give no value.

#### Scenario: Loose probe
- **WHEN** a channel observes a voltage probe that touches nothing during a run
- **THEN** its view has no samples, instead of a line at 0 V

### Requirement: Probe that changes its signal during a run
When a probe starts to measure another signal during a run, every channel that observes it SHALL start an empty capture with the new signal, without restarting the simulation. The other channels SHALL keep theirs.

#### Scenario: Moved to another net
- **WHEN** one channel observes a probe, another one observes a third net, and the probe moves from a net at 5 V to one at 2 V during a run
- **THEN** the first channel only has samples of 2 V and the second one keeps its samples

#### Scenario: Moved along the same net
- **WHEN** a probe moves to another place of the same net, or gets a new label, during a run
- **THEN** the channel keeps its samples

#### Scenario: Other pin of the same component
- **WHEN** a current probe moves from the pin `1` to the pin `2` of `R1` during a run
- **THEN** the channel only has samples with the new sign
