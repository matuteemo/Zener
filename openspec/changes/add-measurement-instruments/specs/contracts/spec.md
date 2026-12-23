# Spec Delta

## ADDED Requirements

### Requirement: Instrument commands
The commands `configure_oscilloscope` and `configure_multimeter` SHALL carry the UUID of a component and all of its settings, and follow the same rules as the other commands: valid under their schema, read back equal and rejected when they are invalid.

#### Scenario: Round trip
- **WHEN** one instance of each command is serialized and read back
- **THEN** the validator accepts it and the value is equal

#### Scenario: Unknown slope
- **WHEN** a `configure_oscilloscope` command has the slope `sideways`
- **THEN** it is rejected with an error that names `slope`

### Requirement: Settings in the circuit
A component of a circuit SHALL be able to hold the settings of an oscilloscope or of a multimeter. A component without them SHALL still be valid.

#### Scenario: Round trip with settings
- **WHEN** a circuit with a configured oscilloscope and a configured multimeter is serialized and read back
- **THEN** the validator accepts it and the value is equal

#### Scenario: Earlier circuit
- **WHEN** a circuit without settings is read
- **THEN** it is valid

### Requirement: Instrument in a component descriptor
A component descriptor SHALL be able to declare its kind of instrument, the signals that it measures, the external source of its test current, the pins that can stay open and the pins that join the ground when they are not connected.

#### Scenario: Round trip with an instrument
- **WHEN** a descriptor with those fields is serialized and read back
- **THEN** the validator accepts it and the value is equal

#### Scenario: Descriptor without an instrument
- **WHEN** a descriptor omits those fields
- **THEN** it is valid
