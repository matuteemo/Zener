# calc Specification

## Purpose

Turns the samples of a signal into engineering results: metrics, cycles and spectrum, and prepares them with a filter and a uniform sample rate.

## Requirements

### Requirement: Metrics of a signal
The metrics SHALL be the RMS value, the RMS value of the alternating part, the mean, the minimum, the maximum and the peak-to-peak value. Each sample SHALL weigh according to the time that it represents.

#### Scenario: Sine with an offset
- **WHEN** a sine of 1 V and 1 kHz with an offset of 2 V is measured over whole cycles at 50 kS/s
- **THEN** its RMS is 2.121 V, its alternating RMS 0.707 V, its mean 2 V and its peak-to-peak value 2 V, within 1 %

#### Scenario: Uneven samples
- **WHEN** a signal is 0 V during 1 s with 1000 samples and then 1 V during 1 s with 10 samples
- **THEN** its mean is 0.5 V, within 1 %

#### Scenario: Highest precise frequency
- **WHEN** a sine whose frequency is a twentieth of the sample rate is measured
- **THEN** its RMS is within 1 % of the exact one

#### Scenario: No samples
- **WHEN** a signal without samples is measured
- **THEN** there are no metrics and nothing fails

### Requirement: Cycles
The frequency and the period SHALL come from the whole cycles of the signal. A constant signal, or one with less than one whole cycle, SHALL have neither.

#### Scenario: Frequency
- **WHEN** a sine of 130 Hz is measured during 0.1 s at 50 kS/s
- **THEN** its frequency is 130 Hz and its period 7.69 ms, within 0.1 %

#### Scenario: Ripple smaller than the signal
- **WHEN** a square signal of 5 V and 100 Hz has a ripple of 0.2 V and 5 kHz
- **THEN** its frequency is 100 Hz, within 1 %

#### Scenario: Numerical noise
- **WHEN** a signal of 5 V varies by 1e-9 V
- **THEN** it has no frequency

### Requirement: Spectrum
The spectrum SHALL give the amplitude of the signal for each frequency from 0 to half the sample rate, and the frequency and amplitude of its highest peak apart from the mean. The number of samples SHALL be a power of two up to 262144.

#### Scenario: Frequency between two lines
- **WHEN** the spectrum of a sine of 1 V at 50 kS/s is computed with 16384 samples for frequencies between 1000 Hz and 1003 Hz
- **THEN** its peak has 1 V within 1 %, and the frequency of the sine within 0.1 Hz

#### Scenario: Close frequencies
- **WHEN** two sines of 1 V, of 1000 Hz and 1005 Hz, are analyzed at 50 kS/s with 65536 samples, and then with 4096
- **THEN** they are two separate peaks in the first spectrum and a single one in the second

#### Scenario: Harmonics
- **WHEN** the spectrum of a square signal between -1 V and 1 V of 1 kHz is computed at 500 kS/s
- **THEN** the lines around 1, 3 and 5 kHz have peaks close to 1.273, 0.424 and 0.255 V, within 16 %, and the interpolated highest peak is 1.273 V within 1 %

#### Scenario: Few samples
- **WHEN** the signal has fewer than 16 samples
- **THEN** there is no spectrum and nothing fails

### Requirement: Low-pass filter
The filter SHALL be of first order with a chosen cutoff frequency, and SHALL give the same result for uneven samples.

#### Scenario: Cutoff
- **WHEN** a sine at the cutoff frequency of 1 kHz is filtered with samples every 20 us
- **THEN** its amplitude is multiplied by 0.707, within 1 %

#### Scenario: Step
- **WHEN** a signal rises from 0 V to 1 V, stays there and is filtered at 100 Hz
- **THEN** it has 0.632 V after 1.59 ms, within 1 %, with even or uneven samples

### Requirement: Uniform sample rate
Resampling SHALL give samples at uniform times by linear interpolation, without depending on how the input is divided into parts.

#### Scenario: Input in parts
- **WHEN** the same uneven samples arrive at once and in parts of three
- **THEN** the result is the same
