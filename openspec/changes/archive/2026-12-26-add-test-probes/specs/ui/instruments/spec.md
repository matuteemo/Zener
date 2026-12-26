# Spec Delta

## MODIFIED Requirements

### Requirement: Oscilloscope panel
The panel SHALL use a dark matte slate instrument layout (including its spectrum plot when visible) with subtle hardware depth, muted non-neon channel colors, and monospace numerical readouts. It SHALL place the waveform screen on the left and grouped controls (timebase, trigger, channels, and acquisition) on the right, show both channels on a 10-by-N grid with the trigger marker and statistics overlay, and offer every oscilloscope setting.

#### Scenario: Volts per division
- **WHEN** a signal of 4 V from peak to peak is shown with 1 V per division, and then with 2 V per division
- **THEN** it covers four divisions, and then two

#### Scenario: Source list
- **WHEN** the user opens the source of a channel
- **THEN** it offers what is wired to its pin and the probes that have a reading, of voltage and of current

#### Scenario: Rate for the next run
- **WHEN** the chosen sample rate is higher than the effective one
- **THEN** the panel shows both and says that the rate needs a new run and can slow it

#### Scenario: Incomplete view
- **WHEN** the view is incomplete or has no trigger
- **THEN** the panel says so

#### Scenario: Dark matte benchtop palette without neon colors
- **WHEN** the oscilloscope panel renders its screen and spectrum plot
- **THEN** it uses a dark matte slate surface, muted non-neon channel colors, and monospace typography for numerical readouts

## ADDED Requirements

### Requirement: Sources of an instrument
The source list of an instrument SHALL have first its own pin, with the pins of other components on its net or the text `Not connected`, and then the name of each probe that has a reading and suits the function. It SHALL have no other net or current, except the source that the channel already uses.

#### Scenario: Wired channel
- **WHEN** a wire joins the first channel of an oscilloscope, the pin `2` of `R1` and the pin `1` of `C1`
- **THEN** the first entry of its list is `Wired: R1.2, C1.1`

#### Scenario: Nothing connected
- **WHEN** a circuit has no probes and nothing is wired to the instrument
- **THEN** its list has only `Not connected`

#### Scenario: Function of the multimeter
- **WHEN** the circuit has the voltage probe `V_out` and the current probe `I_led`
- **THEN** the multimeter offers `V_out` for voltage, `I_led` for current and neither for resistance

#### Scenario: Source chosen without a probe
- **WHEN** a channel observes the net of a pin that has no probe
- **THEN** the list also has that net, chosen, until the user chooses another source

### Requirement: Source list up to date
The source list SHALL follow the probes and wires of the circuit while the panel is open. A probe in use that loses its reading SHALL stay chosen, and the panel SHALL say that it is not connected.

#### Scenario: New label
- **WHEN** a channel observes `TP1` and its label changes to `V_out`
- **THEN** the panel shows `V_out` as the chosen source

#### Scenario: Probe that becomes loose
- **WHEN** the wire under a probe in use is deleted
- **THEN** the source stays chosen and the panel says that it is not connected
