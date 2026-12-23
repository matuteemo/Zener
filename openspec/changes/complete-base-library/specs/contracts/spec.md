# Spec Delta

## ADDED Requirements

### Requirement: Wiper command
The command `set_wiper` SHALL carry the UUID of a component and a position, and follow the same rules as the other commands: valid under its schema, read back equal and rejected when it is invalid.

#### Scenario: Round trip
- **WHEN** a `set_wiper` command with the position 0.25 is serialized and read back
- **THEN** the validator accepts it and the value is equal

#### Scenario: Missing position
- **WHEN** a `set_wiper` command has no `position`
- **THEN** it is rejected with an error that names `position`

### Requirement: Wiper source in a component descriptor
A component descriptor SHALL be able to declare an optional `wiper` text that names the external source that moves its wiper.

#### Scenario: Round trip with a wiper
- **WHEN** a descriptor with `wiper` set to `V{ref}_control` is serialized and read back
- **THEN** the validator accepts it and the value is equal

#### Scenario: Descriptor without a wiper
- **WHEN** a descriptor omits `wiper`
- **THEN** the validator accepts it and reading it back leaves `wiper` empty
