# Spec Delta

## ADDED Requirements

### Requirement: Probes in the circuit
A circuit SHALL be able to hold a list of probes. Each one SHALL have a UUID and a reference, optionally a label, and either a position or a pin of a component. A circuit without the list SHALL still be valid.

#### Scenario: Round trip with probes
- **WHEN** a circuit with a voltage probe with a label and a current probe without one is serialized and read back
- **THEN** the validator accepts it and the value is equal

#### Scenario: Earlier circuit without probes
- **WHEN** a circuit without the list of probes is read
- **THEN** it is valid

### Requirement: Probe commands
The commands `place_probe`, `move_probe` and `set_probe_label` SHALL follow the same rules as the other commands: valid under their schema, read back equal and rejected when they are invalid.

#### Scenario: Round trip
- **WHEN** one instance of each probe command is serialized and read back
- **THEN** the validator accepts it and the value is equal

#### Scenario: Pin missing in the target
- **WHEN** the target of a `place_probe` command has no `pin`
- **THEN** it is rejected with an error that names `pin`

### Requirement: Probe of a channel
A channel of an oscilloscope and the settings of a multimeter SHALL be able to name a probe, in the circuit and in the commands that configure them.

#### Scenario: Round trip with a probe
- **WHEN** a `configure_oscilloscope` command whose first channel names a probe is serialized and read back
- **THEN** the validator accepts it and the value is equal
