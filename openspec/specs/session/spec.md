# session Specification

## Purpose

Single entry point to a Zener project for the interface, agents and tests: it executes commands, answers queries, publishes events and controls the live simulation.

## Related Sections

- [History](history/spec.md) — Undo and redo, steps of the instruments and restored positions.
- [Project files](project-files/spec.md) — Saving, opening and starting projects, the lock of a folder and changes made outside.

## Requirements

### Requirement: Changes only through commands
Every change to the circuit or the simulation SHALL be made by a command that can be written as JSON. Queries SHALL NOT change anything.

#### Scenario: Sample circuit
- **WHEN** the commands of the sample circuit are executed on an empty session
- **THEN** all are accepted and the circuit has five components

### Requirement: Rejected commands
A command that cannot be applied SHALL return an error with a stable code and a readable message, leave the circuit and the simulation as they were, and publish no event.

#### Scenario: Command out of place
- **WHEN** the simulation is paused while none is running
- **THEN** the command is rejected with the code `simulation_not_running`

#### Scenario: Stop without a run
- **WHEN** the simulation is stopped while it is already stopped
- **THEN** the command is rejected with the code `simulation_not_running`

#### Scenario: Resume without a pause
- **WHEN** the simulation is resumed while it is stopped, running or failed
- **THEN** the command is rejected with the code `simulation_not_paused`

#### Scenario: Circuit that cannot be simulated
- **WHEN** a simulation is started and the circuit has no ground
- **THEN** the command is rejected with the code `invalid_circuit` and the simulation stays stopped

### Requirement: Simulation control
The session SHALL start, pause, resume and stop the simulation of its circuit, and report one of the states stopped, running, paused or failed.

#### Scenario: Full cycle
- **WHEN** start, pause, resume and stop are executed in that order
- **THEN** the state becomes running, paused, running and stopped

#### Scenario: Immediate state
- **WHEN** a running simulation is paused and the session is queried before it advances again
- **THEN** the state is paused and the speed is 0

#### Scenario: Restart
- **WHEN** a simulation is started after another one stopped or failed
- **THEN** it runs from time zero and the previous error is cleared

#### Scenario: Start while active
- **WHEN** start is executed while the simulation is running or paused
- **THEN** it is rejected with the code `simulation_active`

#### Scenario: Stop after a failure
- **WHEN** stop is executed while the simulation is failed
- **THEN** the state is stopped and the error is empty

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

### Requirement: Switch operation
A command SHALL open or close a switch in any simulation state. The position SHALL be kept between runs, and a new switch SHALL be open.

#### Scenario: Switch closed during a run
- **WHEN** the switch of the sample circuit is closed while it is running
- **THEN** the brightness of the LED rises from below 0.01 to 0.64, within 0.01, without restarting the simulation

#### Scenario: Switch closed before the run
- **WHEN** the switch is closed while the simulation is stopped, and the simulation is then started
- **THEN** the LED lights up

#### Scenario: UUID in another letter case
- **WHEN** the command names a switch with its UUID in upper case and the circuit has it in lower case
- **THEN** the switch is operated

#### Scenario: Not a switch
- **WHEN** the command names a component that is not a switch
- **THEN** it is rejected with the code `not_a_switch`

#### Scenario: Unknown switch
- **WHEN** the command names a component that the circuit does not have
- **THEN** it is rejected with the code `unknown_component`

### Requirement: Circuit query
The session SHALL return every component with its UUID, library identifier, reference, position, rotation, parameters and pins, and every wire with its UUID and points. Each pin SHALL have its name and its final position in the circuit.

#### Scenario: Data to draw the circuit
- **WHEN** the circuit is queried after loading the sample
- **THEN** every pin position already includes the position and rotation of its component

### Requirement: Net query
The session SHALL return the net of every pin and every wire of the circuit. Two elements SHALL have the same net only when they are connected.

#### Scenario: Nets of the sample circuit
- **WHEN** the nets are queried after loading the sample
- **THEN** the pins that a wire joins have the same net, and the two pins of the resistor have different nets

### Requirement: Simulation query
The session SHALL return the state, the speed as a percentage of real time, the last error, the position of every switch and push button, the position of every wiper and the brightness of every light.

#### Scenario: Paused
- **WHEN** a simulation with its LED lit is paused
- **THEN** the speed is 0 and the LED keeps its brightness

#### Scenario: Not simulating
- **WHEN** the simulation is stopped or failed
- **THEN** the speed and every brightness are 0

#### Scenario: New potentiometer
- **WHEN** a potentiometer is placed and the simulation is queried
- **THEN** its wiper is at 0.5

### Requirement: Failure of the simulator
When the simulator fails, the session SHALL move to the failed state with a readable error and keep the circuit.

#### Scenario: Worker killed
- **WHEN** the simulation worker is killed during a run
- **THEN** the state becomes failed, the error is not empty and a new simulation can be started

#### Scenario: Failure found by a command
- **WHEN** a running simulation is paused and the simulator fails while it handles the command
- **THEN** the command is accepted, the state is failed and one event reports the change of state

### Requirement: Events
The session SHALL notify its subscribers when the circuit, the simulation state, a switch or a wiper changes. Events SHALL be delivered on the thread that calls the session, after the change is visible to queries.

#### Scenario: State queried from an event
- **WHEN** a subscriber queries the session while it handles the event of a started simulation
- **THEN** the state is running

#### Scenario: End of a subscription
- **WHEN** a subscriber ends its subscription
- **THEN** it receives no further events

#### Scenario: Subscription ended from an event
- **WHEN** a subscriber ends its own subscription while it handles an event
- **THEN** it receives no further events and the other subscribers still receive that one

#### Scenario: Subscription made from an event
- **WHEN** a subscriber adds another subscription while it handles an event
- **THEN** the new one receives only the following events, and the other subscribers still receive that one

#### Scenario: Subscription that outlives the session
- **WHEN** a subscription ends after its session was destroyed
- **THEN** nothing happens

#### Scenario: Command without effect
- **WHEN** a command closes a switch that is already closed
- **THEN** it is accepted and no event is published

### Requirement: Responsive session
The session SHALL NOT block its caller for more than 250 ms when it stops a simulation, even if the simulator does not respond.

#### Scenario: Unresponsive worker
- **WHEN** a simulation is stopped while its worker is suspended
- **THEN** the command returns within 250 ms, the state is stopped and the worker no longer exists

### Requirement: Circuit editing
The session SHALL execute the editing commands and publish that the circuit changed.

#### Scenario: Edit during a run
- **WHEN** an element is moved, deleted or gets new parameters while the simulation is running or paused
- **THEN** the command is rejected with the code `simulation_active`

#### Scenario: Unknown element
- **WHEN** an editing command names an element that the circuit does not have
- **THEN** it is rejected with the code `unknown_element`

#### Scenario: Invalid value
- **WHEN** a component gets a parameter that it does not have or a value that it does not allow
- **THEN** the command is rejected with the code `invalid_component`

#### Scenario: Movement out of range
- **WHEN** a movement takes an element outside the range of the coordinates
- **THEN** it is rejected with the code `invalid_circuit`

#### Scenario: Deleted switch
- **WHEN** a switch is deleted
- **THEN** the simulation query no longer reports its position

#### Scenario: Nominal current of a component
- **WHEN** the nominal current of an LED changes from 20 mA to 40 mA and the LED carries the same current as before
- **THEN** its brightness is half of what it was

### Requirement: Signal samples
The session SHALL return the recent samples of the voltage of a net, in volts against the ground, or of the current of a component, in amperes. The samples SHALL cover the latest 5 seconds of simulated time, with at most 500 of them, in increasing order of time and ending with the latest value received. The query SHALL NOT change the circuit or the simulation.

#### Scenario: Current of the sample circuit
- **WHEN** the switch of the sample circuit is closed during a run
- **THEN** the samples of the LED current go from below 0.1 mA to 12.75 mA, within 1 %

#### Scenario: Voltage of a net
- **WHEN** the sample circuit runs with its switch open
- **THEN** the samples of the net of the positive pin of the source are 5 V, within 1 %

#### Scenario: Long run
- **WHEN** a run passes 5 seconds of simulated time
- **THEN** there are at most 500 samples, none is more than 5 seconds older than the latest one, and they span at least 4.9 seconds

#### Scenario: Signal chosen during a run
- **WHEN** a signal is queried for the first time after one second of a run
- **THEN** its samples start before the first 20 ms of the run

#### Scenario: Paused
- **WHEN** a simulation is paused
- **THEN** the samples can still be read and do not change

#### Scenario: Not simulating
- **WHEN** the simulation is stopped or failed
- **THEN** a known signal has no samples

#### Scenario: New run
- **WHEN** a simulation is started again
- **THEN** no sample of the previous run is returned

#### Scenario: UUID in another letter case
- **WHEN** a current is queried with the UUID of its component in upper case and the circuit has it in lower case
- **THEN** its samples are returned

#### Scenario: Unknown signal
- **WHEN** the query names a net or a component that the circuit does not have, the net of the ground, or a component that measures no current
- **THEN** the query reports that the signal does not exist, in any simulation state

### Requirement: Wiper operation
A command SHALL move the wiper of a potentiometer to a position from 0 to 1 in any simulation state. The position SHALL be kept between runs.

#### Scenario: Moved during a run
- **WHEN** a potentiometer joins 5 V to ground and its wiper goes from 0.5 to 0.25 while running
- **THEN** the wiper goes from 2.5 V to 3.75 V, within 1 %, without restarting the simulation

#### Scenario: Moved before the run
- **WHEN** the wiper is moved to 0.25 while the simulation is stopped, and the simulation is then started
- **THEN** the wiper has 3.75 V, within 1 %

#### Scenario: Position out of range
- **WHEN** the command has the position -0.1 or 1.1
- **THEN** it is rejected with the code `invalid_position`

#### Scenario: Not a potentiometer
- **WHEN** the command names a component without a wiper
- **THEN** it is rejected with the code `not_a_potentiometer`

#### Scenario: Unknown component
- **WHEN** the command names a component that the circuit does not have
- **THEN** it is rejected with the code `unknown_component`

### Requirement: Instrument configuration
A command SHALL replace the settings of an oscilloscope or a multimeter in any simulation state, and an event SHALL report the change. Invalid settings SHALL be rejected with an error that names the setting, without changing anything.

#### Scenario: Value out of range
- **WHEN** a command sets 0 volts per division, 0.6 s per division, 3 or 17 vertical divisions, a sample rate of 2 MS/s, a bandwidth of 0, 5000 or 524288 points of spectrum, or an oversampling factor of 0, 3 or 16
- **THEN** it is rejected and names the setting

#### Scenario: Another component
- **WHEN** `configure_oscilloscope` names a resistor
- **THEN** it is rejected with the code `not_an_oscilloscope`

#### Scenario: Default settings
- **WHEN** an oscilloscope has just been placed
- **THEN** it has 1 V per division, 1 ms per division, 8 vertical divisions, 50 kS/s, full bandwidth, an automatic rising trigger at 0 V on its first channel, and a disabled spectrum of 65536 points with the anti-alias filter off and a factor of 4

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
A run SHALL use a maximum step that allows the highest sample rate of the placed instruments, multiplied by the oversampling factor in the oscilloscopes with the anti-alias filter on, and never one above 20 us.

#### Scenario: Two instruments
- **WHEN** a run starts with one instrument at 10 kS/s and another at 200 kS/s
- **THEN** its maximum step is 5 us

#### Scenario: Filter on
- **WHEN** a run starts with an oscilloscope at 50 kS/s with the filter on and a factor of 4
- **THEN** its maximum step is 5 us

#### Scenario: Filter off
- **WHEN** a run starts with the same oscilloscope with the filter off
- **THEN** its maximum step is 20 us

#### Scenario: Low rate with the filter
- **WHEN** a run starts with an oscilloscope at 1 kS/s with the filter on and a factor of 4
- **THEN** its maximum step is 20 us

### Requirement: Rejected movement of a wire end
The session SHALL reject a `move_wire_end` command that the circuit does not accept, with the code of its cause, and the circuit SHALL NOT change.

#### Scenario: Wire that does not exist
- **WHEN** the command names a UUID that is not a wire of the circuit
- **THEN** it is rejected with the code `unknown_element`

#### Scenario: Wire without length
- **WHEN** the new position is the other end of the wire
- **THEN** it is rejected with the code `invalid_circuit`

#### Scenario: Simulation in progress
- **WHEN** the simulation is running or paused
- **THEN** it is rejected with the code `simulation_active`

### Requirement: Overloads of a run
The session SHALL return the overloads of the current run: the component, the name and quantity of the limit, its maximum, the highest value and the time when it was first exceeded. They SHALL stay after the overload ends, and the run SHALL continue. Deleting a component SHALL remove its overloads. A report of a limit that the run does not watch SHALL be ignored.

#### Scenario: Overloaded resistor
- **WHEN** a resistor of 100 Ohm and 0.125 W is fed with 5 V for 5 s
- **THEN** the session returns one overload of its power, with a value between 0.24 W and 0.26 W, and the state is running

#### Scenario: Overload that ended
- **WHEN** a coil without a diode exceeds the voltage of its MOSFET once and the run continues for 1 s
- **THEN** the overload is still returned

#### Scenario: Astable above its limit
- **WHEN** an astable with two NPN transistors runs at 9 V
- **THEN** the emitter-base voltage of both is returned as an overload

#### Scenario: Astable inside its limits
- **WHEN** the same astable runs at 5 V
- **THEN** there are no overloads

#### Scenario: Stopped run
- **WHEN** the run is stopped
- **THEN** its overloads are still returned

#### Scenario: Deleted component
- **WHEN** a component with an overload is deleted after the run is stopped
- **THEN** its overload is no longer returned

#### Scenario: Report of an unknown limit
- **WHEN** the simulator reports a limit that the run does not watch
- **THEN** there are no overloads and the event is not published

#### Scenario: New run
- **WHEN** a simulation is started after a run with overloads
- **THEN** there are no overloads

### Requirement: Overload event
The session SHALL notify its subscribers when an overload appears or its highest value grows.

#### Scenario: Event of an overload
- **WHEN** a limit is exceeded during a run
- **THEN** a subscriber receives the event and finds the overload in its query

#### Scenario: Repeated value
- **WHEN** an overload is reported again without a higher value
- **THEN** that event is not published

#### Scenario: Run without overloads
- **WHEN** every component stays inside its limits
- **THEN** that event is not published

### Requirement: Spectrum without false tones
With the anti-alias filter on, the spectrum of a running circuit SHALL NOT show, inside the valid range, tones that the signal does not have.

#### Scenario: Square signal
- **WHEN** a pulse source gives a square signal between -1 V and 1 V of 1.1 kHz, observed at 50 kS/s with the filter on and a factor of 4
- **THEN** every line between 20 Hz and 20 kHz that is not beside an odd multiple of 1.1 kHz is at least 60 dB below the fundamental, and the fundamental has its exact amplitude within 2 %

#### Scenario: Tone above half the sample rate
- **WHEN** a source of 1 V and 45 kHz is observed with the same settings
- **THEN** no line between 0 and 20 kHz is above 1 mV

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
