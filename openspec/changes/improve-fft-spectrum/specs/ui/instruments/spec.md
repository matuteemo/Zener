# Spec Delta

## MODIFIED Requirements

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

## ADDED Requirements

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
