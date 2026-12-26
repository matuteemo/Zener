# ui/instruments Specification

## Purpose

Shows the panels of the oscilloscope and the multimeter, with their settings, readings, cursors and spectrum. The rest of the window is in [ui](../spec.md).

## Requirements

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

### Requirement: Rotary knob controls
The panel SHALL provide reusable rotary knobs for `V/div`, `Position`, `Time/div`, `Delay`, and `Trigger level`. Each knob SHALL adjust via vertical mouse drag and wheel, apply finer steps with `Shift`, reset on double click, and open exact numeric editing when clicking its readout. Changes SHALL update the display in real time and emit session commands without interfering with the simulation loop.

#### Scenario: Vertical drag and Shift fine adjustment
- **WHEN** the user drags a rotary knob upward normally, and then drags upward the same distance while holding `Shift`
- **THEN** both gestures increase the value, and the `Shift` gesture produces a smaller change than the normal drag

#### Scenario: Scroll wheel steps and decade progression
- **WHEN** the user scrolls upward one step on a `V/div` or `Time/div` knob from `1 V/div` or `1 ms/div`
- **THEN** the value advances along the 1-2-5 decade sequence to `2 V/div` or `2 ms/div` and emits a configuration command

#### Scenario: Double click resets to default
- **WHEN** the user changes a channel position knob to `1.5` divisions and then double clicks the knob
- **THEN** the value resets to `0` divisions and emits a configuration command

#### Scenario: Click on value readout edits exact number
- **WHEN** the user clicks the value readout of a knob, enters an exact numeric value (such as `2.5` or `500m`), and confirms
- **THEN** the knob updates to that exact value and emits a configuration command; invalid text or a rejected command displays the error and restores the previous value

### Requirement: Statistics overlay
The oscilloscope screen SHALL render a compact, semi-transparent statistics overlay anchored in the top-right corner of the plot area showing per-channel `Vpp`, `RMS`, `Min`, `Max`, `Mean`, and `Frequency` (using the channel's unit, `V` or `A`, and monospace formatting). The user SHALL be able to toggle the overlay's visibility without emitting a session command, and dragging cursors SHALL remain unobstructed.

#### Scenario: Metrics shown in overlay
- **WHEN** channel 1 receives a 1 kHz sine wave with `Vpp = 2 V`, `RMS = 0.707 V`, `Mean = 0 V`, `Min = -1 V`, and `Max = 1 V`
- **THEN** the overlay displays `Vpp`, `RMS`, `Min`, `Max`, `Mean`, and `Frequency` for channel 1 with engineering units

#### Scenario: Toggle statistics overlay visibility
- **WHEN** the user toggles the statistics overlay control off and then back on
- **THEN** the overlay hides and reappears without emitting any session command

#### Scenario: Cursors remain interactive with overlay visible
- **WHEN** cursors and the statistics overlay are both enabled and the user drags a cursor on the screen
- **THEN** the cursor moves and updates its readout without being blocked by the overlay

### Requirement: Channel visibility
The oscilloscope panel SHALL offer a toggle for each channel that shows or hides it, also while the display is on hold. Both channels SHALL be visible when the panel opens. The toggle SHALL NOT emit a command nor change the capture or the trigger. A hidden channel SHALL have no trace, statistics, scale label, spectrum or peak readout. The value cursors SHALL use the scale and unit of channel 1, or those of channel 2 when it is the only visible one.

#### Scenario: Hide a channel
- **WHEN** the user hides channel 1 while the trigger is on it
- **THEN** only channel 2 is shown, in the waveform and in the spectrum, and its trace keeps the same trigger

#### Scenario: Cursors on the visible channel
- **WHEN** only channel 2 is visible and it measures a current
- **THEN** the value cursors keep their place on the screen and show their difference in amperes, with the scale of channel 2

### Requirement: Display hold
The oscilloscope panel SHALL provide a local Hold toggle that freezes the displayed waveforms, trigger marker, statistics overlay, and spectrum without pausing the simulation or emitting a session command. While held, the panel SHALL indicate the held state and keep cursors, the statistics toggle, and vertical scaling (`V/div`, `Position`) interactive on the frozen trace; releasing Hold SHALL immediately resume live updates.

#### Scenario: Freeze live waveform without pausing simulation
- **WHEN** the user enables Hold during a running simulation and new samples arrive on subsequent ticks
- **THEN** the screen keeps displaying the frozen trace and metrics, indicates the held state, and emits no session command

#### Scenario: Inspect frozen trace with cursors and vertical controls
- **WHEN** Hold is active and the user drags time cursors or adjusts a channel's `V/div` or `Position` knob
- **THEN** the cursor readout updates and the frozen trace rescales or shifts vertically on screen without replacing the captured view

#### Scenario: Resume live updates
- **WHEN** the user disables Hold after newer simulation frames have arrived
- **THEN** the screen and statistics overlay immediately update to the latest live view

### Requirement: Cursors
The oscilloscope panel SHALL offer two time cursors and two value cursors that the user drags, and show the difference between them. Moving a cursor SHALL NOT emit a command. The time cursors SHALL keep their place on the screen while the simulation runs.

#### Scenario: One cycle
- **WHEN** the time cursors are one cycle of a 1 kHz sine apart
- **THEN** the panel shows 1 ms and 1 kHz

### Requirement: Spectrum display
The oscilloscope panel SHALL present the spectrum analyzer in a dedicated **FFT** tab separate from the time-domain **Oscilloscope** tab, with the frequency and amplitude of the highest peak, the selectable number of points, the resolution and signal duration needed, and a local toggle to switch the vertical magnitude scale and peak readout between linear units and decibels, always with their reference.

#### Scenario: Peak
- **WHEN** a sine of 1 V and 1 kHz is observed and the spectrum is shown
- **THEN** the panel shows a peak of 1 V at 1 kHz

#### Scenario: Number of points
- **WHEN** the user chooses 262144 points at 50 kS/s
- **THEN** the panel shows a resolution of 0.19 Hz and 5.2 s of signal, and says how many points are in use while the capture fills

#### Scenario: Dedicated FFT tab enables spectrum acquisition
- **WHEN** the user switches from the Oscilloscope tab to the FFT tab while spectrum acquisition is off
- **THEN** the dedicated FFT plot is shown at full display height and spectrum acquisition is enabled

#### Scenario: Decibel scale toggle
- **WHEN** the user toggles the FFT scale to `dB` on a spectrum containing a 1 V peak at 1 kHz
- **THEN** the spectrum plot uses logarithmic decibel spacing (`20 log10`), the peak readout displays `0.0 dBVp`, and no session command is emitted

### Requirement: Multimeter panel
The panel SHALL offer the functions voltage, current and resistance, the DC, AC or total value of the first two, the source, the sample rate and the bandwidth.

#### Scenario: Function changed during a run
- **WHEN** the user changes from voltage to resistance during a run
- **THEN** the panel shows ohms without restarting the simulation

#### Scenario: No valid resistance
- **WHEN** the reading is over range or the circuit is powered
- **THEN** the panel says which of both it is and shows no number

### Requirement: Sides of the spectrum
The FFT tab SHALL offer a toggle between one side, from 0 to half the sample rate, and two sides, from minus half the sample rate to half of it. One side SHALL be the initial view, and the toggle SHALL NOT emit a command.

#### Scenario: Two sides
- **WHEN** the user changes to two sides with a sine of 1 V and 1 kHz at 50 kS/s
- **THEN** the axis goes from -25 kHz to 25 kHz with 0 Hz in its center, the graph has peaks at -1 kHz and 1 kHz, and the readout shows 500 mV at 1 kHz

#### Scenario: Back to one side
- **WHEN** the user returns to one side
- **THEN** the axis starts at 0 Hz and the readout shows 1 V at 1 kHz

#### Scenario: Display on hold
- **WHEN** the user changes the sides while the display is on hold
- **THEN** the held spectrum is drawn again with the chosen sides

### Requirement: Amplitude or power
The FFT tab SHALL offer a toggle between the amplitude and the power of each line. Amplitude SHALL be the initial view, and the toggle SHALL NOT emit a command.

#### Scenario: Linear power
- **WHEN** the user chooses power with a sine of 1 V and 1 kHz
- **THEN** the axis uses V² and the peak readout shows 0.5 V² at 1 kHz

#### Scenario: Power in decibels
- **WHEN** the user also chooses decibels
- **THEN** the peak readout shows `-3.0 dBV`

### Requirement: Reference of the scale
The axis and the peak readouts SHALL name their unit: V or A for amplitude, V² or A² for power, `dBVp` or `dBAp` for amplitude in decibels, and `dBV` or `dBA` for power in decibels. When the two channels have different units, the axis SHALL name both.

#### Scenario: Current in decibels
- **WHEN** a channel measures a current of 1 A peak and the scale is in decibels of amplitude
- **THEN** its peak readout shows `0.0 dBAp`

#### Scenario: Channels with different units
- **WHEN** one channel measures a voltage, the other one a current, and the scale is in decibels of power
- **THEN** the axis names `dBV` and `dBA`

### Requirement: Anti-alias controls
The FFT tab SHALL offer an anti-alias button and an oversampling factor of 1, 2, 4 or 8. It SHALL show the step that they need and, while the filter is on, the highest frequency whose false tones are removed. Both controls SHALL be settings of the oscilloscope.

#### Scenario: Default factor
- **WHEN** the user turns on the filter at 50 kS/s with a factor of 4 and starts a run
- **THEN** the panel shows a step of 5 us and protection up to 180 kHz

#### Scenario: Factor for the next run
- **WHEN** the user changes the factor from 1 to 4 during a run with steps of 20 us
- **THEN** the panel shows that the factor in effect is 1, and that 4 needs a new run and can slow it

### Requirement: Nyquist limits
The graph SHALL reach half the sample rate and name it as the Nyquist limit. With the filter on, it SHALL mark the part beyond the valid range. With the filter off, or with a factor in effect of 1, the panel SHALL warn that content above half the sample rate can appear as false tones. With the filter on and a factor in effect of 1, it SHALL also warn that high frequencies lose amplitude.

#### Scenario: Valid range
- **WHEN** the filter is on at 50 kS/s
- **THEN** the graph marks the part from 20 kHz to 25 kHz, and also from -25 kHz to -20 kHz with two sides

#### Scenario: Warning
- **WHEN** the filter is turned off, or its factor in effect is 1
- **THEN** the warning is shown, and it disappears with the filter on and a factor in effect of 2 or more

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
