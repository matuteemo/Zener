# Spec Delta

## ADDED Requirements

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
