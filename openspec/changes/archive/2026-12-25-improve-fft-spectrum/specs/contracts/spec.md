# Spec Delta

## ADDED Requirements

### Requirement: Anti-alias settings
The spectrum settings of an oscilloscope SHALL carry whether the anti-alias filter is on and its oversampling factor, in the circuit and in `configure_oscilloscope`. Both fields SHALL be required, as the other spectrum settings are.

#### Scenario: Round trip with the filter
- **WHEN** a `configure_oscilloscope` command and a circuit, both with the filter on and a factor of 8, are serialized and read back
- **THEN** the validator accepts them and the values are equal

#### Scenario: Missing factor
- **WHEN** the spectrum settings omit the oversampling factor
- **THEN** they are rejected with an error that names `oversampling`
