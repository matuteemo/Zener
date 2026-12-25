# instruments Specification

## Purpose

Provides the virtual oscilloscope and multimeter: what they capture from a running simulation, what they show and what they read.

## Requirements

### Requirement: Capture
Each channel SHALL filter its signal at its bandwidth and then keep it at the sample rate of the instrument, up to 262144 samples. A new sample rate, bandwidth or source SHALL start an empty capture.

#### Scenario: Default rate
- **WHEN** a run with a default oscilloscope passes 6 s
- **THEN** its channels have the latest 5.24 s, with 50000 samples for each second

#### Scenario: Limited memory
- **WHEN** an instrument captures at 1 MS/s during 1 s
- **THEN** it has the latest 0.26 s

#### Scenario: Limited bandwidth
- **WHEN** a channel with a bandwidth of 1 kHz captures a sine of 1 V and 1 kHz
- **THEN** its amplitude is 0.707 V, within 1 %

#### Scenario: False frequency
- **WHEN** a sine of 1.1 kHz is captured at 1 kS/s with full bandwidth
- **THEN** the capture shows 100 Hz, as a real instrument does

#### Scenario: New run
- **WHEN** a simulation starts again
- **THEN** the captures have no sample of the previous run

### Requirement: Effective sample rate
The sample rate SHALL be from 1 kS/s to 1 MS/s. The effective rate SHALL NOT exceed the one that the step of the current run allows, and SHALL be available next to the requested one.

#### Scenario: Higher rate during a run
- **WHEN** the rate changes from 50 kS/s to 200 kS/s during a run with steps of 20 us
- **THEN** the effective rate stays at 50 kS/s until the next run, where it is 200 kS/s

#### Scenario: Lower rate during a run
- **WHEN** the rate changes from 50 kS/s to 10 kS/s during a run
- **THEN** the effective rate is 10 kS/s without a new run

### Requirement: Oscilloscope view
The view SHALL cover ten divisions of time around the trigger, moved by the delay. For a requested number of columns it SHALL give the lowest and the highest value of each channel in each column, and the metrics of the whole cycles in the window, or of the whole window without cycles.

#### Scenario: Narrow peak
- **WHEN** a pulse of 100 us lies inside a window of 5 s that is requested with 500 columns
- **THEN** its full height is in one of the columns

#### Scenario: Metrics of the window
- **WHEN** a window contains 2.5 cycles of a sine without offset
- **THEN** the mean of the channel is 0, within 1 % of the amplitude

#### Scenario: Zoom while paused
- **WHEN** the simulation is paused and the time per division or the delay changes
- **THEN** the view shows that part of the capture

#### Scenario: Lost samples
- **WHEN** samples of a channel were lost inside the window
- **THEN** the view says that it is incomplete

### Requirement: Edge trigger
The trigger SHALL be the latest crossing of its level, on its channel and with its slope, that has a complete window after it. In automatic mode, a window without a crossing SHALL show the latest samples. In normal mode, the view SHALL keep the last window with a trigger.

#### Scenario: Stable picture
- **WHEN** a sine is observed in two different moments with a rising trigger at 0 V
- **THEN** the trigger is at the same place in both views and the signal rises through 0 V there

#### Scenario: Falling slope
- **WHEN** the slope is falling
- **THEN** the signal falls through the level at the trigger

#### Scenario: Automatic without a crossing
- **WHEN** the signal is a constant 5 V and the level is 1 V
- **THEN** the view shows the latest samples and says that there is no trigger

#### Scenario: Normal without a crossing
- **WHEN** a signal in normal mode stops crossing the level
- **THEN** the view keeps the last window that had a trigger

#### Scenario: Zoom out of a single event
- **WHEN** the time per division grows in normal mode while the capture still has the samples around the event
- **THEN** the view shows all of them, also after they leave the capture

### Requirement: Spectrum of a channel
While its spectrum is enabled, the oscilloscope SHALL give the spectrum of the latest samples of each channel, with the chosen number of points: a power of two from 4096 to 262144. With fewer samples it SHALL use the largest power of two available. The spectrum SHALL say how many points it used and its resolution.

#### Scenario: Known sine
- **WHEN** a channel captures a sine of 1 V and 1 kHz
- **THEN** the highest peak of its spectrum is 1 V at 1 kHz, within 1 %

#### Scenario: Resolution
- **WHEN** the points change from 16384 to 262144 at 50 kS/s and the capture is full
- **THEN** the resolution goes from 3.05 Hz to 0.19 Hz

#### Scenario: Capture that is filling
- **WHEN** 262144 points are chosen and the capture has 40000 samples
- **THEN** the spectrum uses 32768 points and says so

#### Scenario: Disabled
- **WHEN** the spectrum is not enabled
- **THEN** none is computed

### Requirement: Voltage and current readings
The multimeter SHALL give the mean, the RMS of the alternating part and the total RMS of its voltage or current. It SHALL use the latest whole cycles that cover at least 0.2 s, or the latest 0.2 s without cycles. When the latest 0.2 s are constant, it SHALL use them alone.

#### Scenario: Alternating voltage
- **WHEN** it measures a sine of 5 V and 50 Hz with an offset of 1 V
- **THEN** it reads 1 V DC, 3.536 V AC and 3.674 V in total, within 1 %

#### Scenario: Slow signal
- **WHEN** it measures a sine of 5 V and 1 Hz after two cycles
- **THEN** it reads 3.536 V AC, within 1 %

#### Scenario: Change of a direct voltage
- **WHEN** a direct voltage changes from 5 V to 2 V
- **THEN** it reads 2 V 0.25 s later, within 1 %

#### Scenario: Direct voltage after pulses
- **WHEN** an input stays at 5 V after two pulses
- **THEN** it reads 5 V DC and 0 V AC 0.25 s later, within 1 %

### Requirement: Resistance reading
The multimeter SHALL measure resistance with its own test source. It SHALL report over range above 100 MOhm, and a powered circuit instead of a value when the circuit drives its input.

#### Scenario: Known resistors
- **WHEN** it measures resistors of 1 Ohm, 10 kOhm, 1 MOhm and 10 MOhm
- **THEN** each reading is within 1 %

#### Scenario: Open input
- **WHEN** its input is connected to nothing
- **THEN** it reports over range

#### Scenario: Powered circuit
- **WHEN** its input is on a divider that gives 2.5 V
- **THEN** it reports a powered circuit and no value

### Requirement: Filtered signal for the spectrum
While the anti-alias filter of an oscilloscope is on, its spectra SHALL come from the signal of each channel after the bandwidth of the channel and the anti-alias filter. The view, the metrics and the capture of the waveform SHALL be the same as with the filter off.

#### Scenario: False tone removed
- **WHEN** a sine of 1 V and 45 kHz is captured at 50 kS/s with steps of 5 us, first with the filter off and then with it on
- **THEN** the first spectrum has a line at 5 kHz above 0.5 V, and the second one has no line above 1 mV between 0 and 20 kHz

#### Scenario: Same waveform
- **WHEN** a signal is captured by two oscilloscopes that only differ in the filter
- **THEN** their views and metrics are equal

#### Scenario: Turned on during a run
- **WHEN** the filter is turned on during a run
- **THEN** the waveform keeps its samples, and the spectrum starts with the samples that arrive from then on

### Requirement: Factor in effect
The oversampling factor in effect SHALL be the steps of the current run in each sample of the oscilloscope. It SHALL be available next to the chosen one, with the step of the run.

#### Scenario: Higher factor during a run
- **WHEN** the factor changes from 1 to 4 during a run with steps of 20 us at 50 kS/s
- **THEN** the factor in effect stays at 1 until the next run, where it is 4

#### Scenario: Smaller step than needed
- **WHEN** an oscilloscope at 50 kS/s has a factor of 2 and the run has steps of 5 us
- **THEN** its factor in effect is 4

### Requirement: Frequency limits of the spectrum
The oscilloscope SHALL give half its sample rate and, with the filter on, the end of its valid range, `0.4 fs`, and the highest frequency whose false tones are removed, `(M - 0.4) fs`, with the effective sample rate and the factor in effect. With the filter on, the highest peak SHALL be searched only inside the valid range.

#### Scenario: Default factor
- **WHEN** an oscilloscope at 50 kS/s has the filter on with a factor in effect of 4
- **THEN** its limits are 25 kHz, 20 kHz and 180 kHz

#### Scenario: Filter off
- **WHEN** the filter is off
- **THEN** only half the sample rate is given

#### Scenario: Peak outside the valid range
- **WHEN** a signal has sines of 1 V at 23 kHz and 0.1 V at 1 kHz, at 50 kS/s with the filter on
- **THEN** the highest peak is the one at 1 kHz
