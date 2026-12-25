# Spec Delta

## ADDED Requirements

### Requirement: Use of every sample
The spectrum of N samples SHALL use all of them, from `n = 0` to `n = N - 1`, with a window whose period is exactly N samples.

#### Scenario: Whole cycles
- **WHEN** the spectrum of a sine of 1 V with exactly 1024 cycles in 16384 samples is computed
- **THEN** its line has 1 V, the two lines beside it 0.5 V, and every other line less than 1e-9 V

### Requirement: One-sided and two-sided spectra
The spectrum SHALL be available with one side, from 0 to half the sample rate, or with two, from minus half the sample rate to half of it. With two sides, the amplitude of a tone SHALL be divided equally between its negative and its positive frequency. The mean and the line at half the sample rate SHALL appear once and SHALL never be doubled.

#### Scenario: Tone with one side
- **WHEN** a sine of 1 V and 1 kHz is shown with one side
- **THEN** its highest peak has 1 V at 1 kHz, within 1 %, and there are no negative frequencies

#### Scenario: Tone with two sides
- **WHEN** the same sine is shown with two sides
- **THEN** it has 0.5 V at -1 kHz and at 1 kHz, within 1 %, and its highest peak is given at 1 kHz

#### Scenario: Mean
- **WHEN** a constant signal of 5 V is shown with one side and with two
- **THEN** the line at 0 Hz has 5 V in both, within 1 %

#### Scenario: Half the sample rate
- **WHEN** a signal alternates between 1 V and -1 V at each sample
- **THEN** the line at half the sample rate has 1 V in both, within 1 %, and appears once

### Requirement: Power of each line
The spectrum SHALL be able to give the power of each line as the square of its RMS value, instead of its amplitude. The sum of the power of all lines SHALL be the same with one side and with two.

#### Scenario: Power of a tone
- **WHEN** the power of a sine of 1 V and 1 kHz is shown
- **THEN** its highest peak has 0.5 V² with one side and 0.25 V² with two, within 2 %

#### Scenario: Power of the mean
- **WHEN** the power of a constant signal of 5 V is shown
- **THEN** the line at 0 Hz has 25 V² with one side and with two, within 1 %

#### Scenario: Same total
- **WHEN** the power of a signal with a mean of 1 V and sines of 1 V at 1 kHz and 0.5 V at 3 kHz is added over all the lines
- **THEN** the sums with one side and with two are equal, within 1e-9 of their value

### Requirement: Decibels of a line
The decibels of an amplitude SHALL be `20 log10` of its ratio to a peak of 1, and those of a power `10 log10` of its ratio to 1. Values of zero, or below -120 dB, SHALL give -120 dB.

#### Scenario: Reference of the amplitude
- **WHEN** the amplitudes 1 V and 0.1 V are given in decibels
- **THEN** they are 0 dB and -20 dB, within 0.01 dB

#### Scenario: Reference of the power
- **WHEN** the powers 1 V² and 0.5 V² are given in decibels
- **THEN** they are 0 dB and -3.01 dB, within 0.01 dB

#### Scenario: Nothing to measure
- **WHEN** a line has the value 0
- **THEN** it gives -120 dB and nothing fails

### Requirement: Anti-alias filter
The filter SHALL reduce a signal with uneven samples to a uniform sample rate `fs`. When the input has at least R samples per second, content from `0.6 fs` to `R - 0.4 fs` SHALL cause no line above -60 dB of its amplitude between 0 and `0.4 fs`. The result SHALL NOT depend on how the input is divided into parts.

#### Scenario: Content above the range
- **WHEN** sines of 1 V, of 45 kHz and 95 kHz, sampled each 5 us, are reduced to 50 kS/s
- **THEN** no line between 0 and 20 kHz is above -60 dB

#### Scenario: Low rate
- **WHEN** a sine of 1 V and 3.6 kHz, sampled each 20 us, is reduced to 1 kS/s
- **THEN** no line between 0 and 400 Hz is above -60 dB

#### Scenario: Input in parts
- **WHEN** the same uneven samples arrive at once and in parts of three
- **THEN** the result is the same

### Requirement: Accuracy of the filtered signal
Between 0 and `0.4 fs`, the filter SHALL keep the amplitude of a sine within 1 % when the input has at least `4 fs` samples per second, and within 4 % when it has at least `2 fs`.

#### Scenario: Factor of 4
- **WHEN** sines of 1 V, of 100 Hz, 10 kHz and 19.9 kHz, sampled each 5 us, are reduced to 50 kS/s
- **THEN** each one keeps 1 V, within 1 %

#### Scenario: Factor of 2
- **WHEN** the same sines, sampled each 10 us, are reduced to 50 kS/s
- **THEN** each one keeps 1 V, within 4 %

#### Scenario: Fast edges
- **WHEN** a square signal between -1 V and 1 V of 1.1 kHz, with edges of 0.45 us and samples each 5 us between them, is reduced to 50 kS/s
- **THEN** its harmonics up to 20 kHz have their exact amplitude within 1 %, and no other line is above -60 dB of the fundamental
