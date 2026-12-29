# Spec Delta

## ADDED Requirements

### Requirement: History and project commands
The commands `undo`, `redo`, `new_project`, `open_project` and `save_project` SHALL follow the same rules as the other commands: valid under their schema, read back equal and rejected when they are invalid. `open_project` SHALL carry the path of a folder, and `save_project` SHALL be able to carry one and the order to replace the changes made outside.

#### Scenario: Round trip
- **WHEN** one instance of each command is serialized and read back, with and without the optional fields of `save_project`
- **THEN** the validator accepts it and the value is equal

#### Scenario: Open without a path
- **WHEN** an `open_project` command has no `path`
- **THEN** it is rejected with an error that names `path`

### Requirement: Project settings format
The settings of a project SHALL carry the version of the format, the UUIDs of the closed switches and the positions of the moved wipers.

#### Scenario: Round trip
- **WHEN** the settings of a project with a closed switch and a wiper at 0.25 are serialized and read back
- **THEN** the validator accepts them and the value is equal

#### Scenario: Version of a later format
- **WHEN** the settings have the version 2
- **THEN** they are rejected with an error that names `format_version`

### Requirement: Readable text
Serialized formats SHALL have one field on each line and a stable order, so that equal values give identical text and a small change gives a small difference.

#### Scenario: One value changed
- **WHEN** a circuit is serialized before and after the resistance of one component changes
- **THEN** the two texts differ in one line
