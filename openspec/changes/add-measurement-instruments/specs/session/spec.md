# Spec Delta

## MODIFIED Requirements

### Requirement: Circuit locked while simulating
Commands that edit the circuit SHALL be rejected while the simulation is running or paused, except for the settings of the instruments.

#### Scenario: Edit during a run
- **WHEN** a component is placed while the simulation is running
- **THEN** the command is rejected with the code `simulation_active`

#### Scenario: Settings during a run
- **WHEN** the volts per division of an oscilloscope change while the simulation is running
- **THEN** the command is accepted and the simulation continues

## ADDED Requirements

### Requirement: Instrument configuration
A command SHALL replace the settings of an oscilloscope or a multimeter in any simulation state, and an event SHALL report the change. Invalid settings SHALL be rejected with an error that names the setting, without changing anything.

#### Scenario: Value out of range
- **WHEN** a command sets 0 volts per division, 0.6 s per division, 3 or 17 vertical divisions, a sample rate of 2 MS/s, a bandwidth of 0, or 5000 or 524288 points of spectrum
- **THEN** it is rejected and names the setting

#### Scenario: Another component
- **WHEN** `configure_oscilloscope` names a resistor
- **THEN** it is rejected with the code `not_an_oscilloscope`

#### Scenario: Default settings
- **WHEN** an oscilloscope has just been placed
- **THEN** it has 1 V per division, 1 ms per division, 8 vertical divisions, 50 kS/s, full bandwidth, an automatic rising trigger at 0 V on its first channel, and a disabled spectrum of 65536 points

#### Scenario: Without effect
- **WHEN** a command sets the settings that the instrument already has
- **THEN** it is accepted and no event is published

### Requirement: Source of a channel
The settings SHALL be able to choose the net of a pin or the current of a component as the source of a channel, instead of its wired pin. A chosen source SHALL NOT load the circuit.

#### Scenario: Chosen net
- **WHEN** a channel without wires chooses the net of a pin at 5 V behind 1 MOhm
- **THEN** it reads 5 V, within 1 %

#### Scenario: Chosen during a run
- **WHEN** the source of a channel changes during a run
- **THEN** the channel captures the new signal without restarting the simulation, and only from the moment when every step arrives

#### Scenario: Source that cannot be measured
- **WHEN** a command chooses a component or a pin that does not exist, the current of a component that measures none, a current for the voltage function, a voltage for the current function, or any source for the resistance function
- **THEN** it is rejected and names the source

### Requirement: Instrument queries
The session SHALL return the settings, the view and the spectrum of an oscilloscope, and the settings and the reading of a multimeter. A query SHALL NOT change the circuit or the simulation.

#### Scenario: Live oscilloscope
- **WHEN** a sine of 1 V and 1 kHz is observed during a run
- **THEN** its RMS is 0.707 V and its frequency 1 kHz, within 1 %

#### Scenario: Stopped
- **WHEN** the simulation is stopped or failed
- **THEN** a view has no samples and a reading has no value

#### Scenario: Another component
- **WHEN** the query names a component that is not that instrument
- **THEN** the result is empty

### Requirement: Spectrum in the background
Spectra SHALL be computed without blocking the thread that calls the session, and an event SHALL report each new one on that thread. A spectrum of an earlier run, or of settings that no longer apply, SHALL NOT be returned.

#### Scenario: Largest spectrum
- **WHEN** both channels compute 262144 points
- **THEN** the calls to the session do not wait for the result, and the event arrives in a later one

#### Scenario: Simulation stopped meanwhile
- **WHEN** the simulation stops while a spectrum is being computed
- **THEN** the command does not wait for it and the result is discarded

### Requirement: Limited load of the spectra
All the spectra together SHALL use at most a quarter of one processor core, by lowering how often they are renewed. They SHALL NOT be renewed more than ten times a second.

#### Scenario: Four oscilloscopes at the maximum
- **WHEN** four oscilloscopes compute 262144 points on both channels
- **THEN** the computation takes at most a quarter of the elapsed time and all four are renewed

### Requirement: Step of a run
A run SHALL use a maximum step that allows the highest sample rate of the placed instruments, and never one above 20 us.

#### Scenario: Two instruments
- **WHEN** a run starts with one instrument at 10 kS/s and another at 200 kS/s
- **THEN** its maximum step is 5 us
