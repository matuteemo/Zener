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
