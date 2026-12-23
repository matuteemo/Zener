# Spec Delta

## ADDED Requirements

### Requirement: Editing commands
The commands `move_elements`, `delete_elements` and `set_parameters` SHALL follow the same rules as the other commands: valid under their schema, read back equal and rejected when they are invalid.

#### Scenario: Round trip
- **WHEN** one instance of each editing command is serialized and read back
- **THEN** the validator accepts it and the value is equal

#### Scenario: Element that is not a UUID
- **WHEN** a `delete_elements` command has `abc` in its list
- **THEN** it is rejected with an error that names the list

### Requirement: Positive parameters
A component descriptor SHALL be able to list the parameters that must be above zero.

#### Scenario: Descriptor without the list
- **WHEN** a descriptor does not have the list
- **THEN** it is valid and its parameters accept any finite number
