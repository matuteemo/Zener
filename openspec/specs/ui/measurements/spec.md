# ui/measurements Specification

## Purpose

Shows the signals of a simulation in the graph of the window and in the panels of the oscilloscope and the multimeter. The rest of the window is in [../spec.md](../spec.md).

## Requirements

### Requirement: Signal graph
The signal graph SHALL plot one selected signal, and optionally a second one to compare it with, against time over a trailing 5-second window, showing SI engineering units (`n`, `µ`, `m`, base `V` or `A`) and mapping known samples proportionally inside the plot area. Signals whose total variation is at most `max(1e-6 * |v|, 1e-12)` SHALL be treated as constant and centered vertically without amplifying solver noise, and empty input SHALL render cleanly.

#### Scenario: Known samples
- **WHEN** the graph receives samples rising from 0 to 12.75 mA between 0 s and 4 s
- **THEN** the plotted point at 4 s lies to the right of and above the plotted point at 0 s, and pixels along the trace are drawn inside the plot area

#### Scenario: Constant signal
- **WHEN** the graph receives samples that all have the value 5 V
- **THEN** every sample maps to the vertical center of the plot area and the trace renders without error

#### Scenario: Nearly constant signal
- **WHEN** the graph receives samples around 1.43388 V varying by 1e-9 V
- **THEN** every sample stays near the vertical center instead of spanning the full height of the plot area

#### Scenario: No samples
- **WHEN** the graph receives no samples
- **THEN** it renders an empty state without error

#### Scenario: Two signals with the same unit
- **WHEN** the graph shows an input of 1 V and an output of 4 V
- **THEN** both use the same time axis and the same scale, and each trace has its own color and its latest value

#### Scenario: Overlapping signals
- **WHEN** both traces have the same shape and place
- **THEN** the second one is dashed, so both are visible

#### Scenario: Long name
- **WHEN** the name of a signal does not fit beside its latest value
- **THEN** the name is shortened and the value stays readable

#### Scenario: Two signals with different units
- **WHEN** the graph shows a voltage and a current
- **THEN** each one uses its own scale, with the axis of the second one on the right

#### Scenario: Comparison removed
- **WHEN** the second signal is removed
- **THEN** the graph is the same as before it was added

### Requirement: Comparison selector
The main window SHALL offer in *Compare with* the same signals as the signal selector, and plot the chosen one together with the main signal. It SHALL be disabled while no main signal is chosen. A compared signal SHALL follow the rules of the main one on pause, on stop and when the circuit changes.

#### Scenario: Input and output of an amplifier
- **WHEN** the user chooses the input as the signal and the output in *Compare with* during a run
- **THEN** the graph shows both signals

#### Scenario: No main signal
- **WHEN** the user chooses `None` as the main signal
- **THEN** *Compare with* is disabled and changes to `None`, and the graph shows no signal

#### Scenario: Stop
- **WHEN** a run with two chosen signals is stopped
- **THEN** the graph is empty and both signals stay chosen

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
The panel SHALL show both channels on a grid with ten horizontal divisions and the chosen number of vertical ones, the place of the trigger and the metrics of each channel, with its minimum and maximum. It SHALL offer every setting of the oscilloscope.

#### Scenario: Volts per division
- **WHEN** a signal of 4 V from peak to peak is shown with 1 V per division, and then with 2 V per division
- **THEN** it covers four divisions, and then two

#### Scenario: Source list
- **WHEN** the user opens the source of a channel
- **THEN** it offers its wired pin and the same nets and currents as the signal selector

#### Scenario: Rate for the next run
- **WHEN** the chosen sample rate is higher than the effective one
- **THEN** the panel shows both and says that the rate needs a new run and can slow it

#### Scenario: Incomplete view
- **WHEN** the view is incomplete or has no trigger
- **THEN** the panel says so

### Requirement: Cursors
The oscilloscope panel SHALL offer two time cursors and two value cursors that the user drags, and show the difference between them. Moving a cursor SHALL NOT emit a command. The time cursors SHALL keep their place on the screen while the simulation runs.

#### Scenario: One cycle
- **WHEN** the time cursors are one cycle of a 1 kHz sine apart
- **THEN** the panel shows 1 ms and 1 kHz

### Requirement: Spectrum display
The oscilloscope panel SHALL be able to show the spectrum of its channels, with the frequency and amplitude of the highest peak. It SHALL offer the number of points, and show the resolution and the duration of signal that it needs.

#### Scenario: Peak
- **WHEN** a sine of 1 V and 1 kHz is observed and the spectrum is shown
- **THEN** the panel shows a peak of 1 V at 1 kHz

#### Scenario: Number of points
- **WHEN** the user chooses 262144 points at 50 kS/s
- **THEN** the panel shows a resolution of 0.19 Hz and 5.2 s of signal, and says how many points are in use while the capture fills

### Requirement: Multimeter panel
The panel SHALL offer the functions voltage, current and resistance, the DC, AC or total value of the first two, the source, the sample rate and the bandwidth.

#### Scenario: Function changed during a run
- **WHEN** the user changes from voltage to resistance during a run
- **THEN** the panel shows ohms without restarting the simulation

#### Scenario: No valid resistance
- **WHEN** the reading is over range or the circuit is powered
- **THEN** the panel says which of both it is and shows no number
