# Spec Delta

## MODIFIED Requirements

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

## ADDED Requirements

### Requirement: Spectrum without false tones
With the anti-alias filter on, the spectrum of a running circuit SHALL NOT show, inside the valid range, tones that the signal does not have.

#### Scenario: Square signal
- **WHEN** a pulse source gives a square signal between -1 V and 1 V of 1.1 kHz, observed at 50 kS/s with the filter on and a factor of 4
- **THEN** every line between 20 Hz and 20 kHz that is not beside an odd multiple of 1.1 kHz is at least 60 dB below the fundamental, and the fundamental has its exact amplitude within 2 %

#### Scenario: Tone above half the sample rate
- **WHEN** a source of 1 V and 45 kHz is observed with the same settings
- **THEN** no line between 0 and 20 kHz is above 1 mV
