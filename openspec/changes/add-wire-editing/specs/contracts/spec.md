# Spec Delta

## MODIFIED Requirements

### Requirement: Editing commands
The commands `move_elements`, `move_wire_end`, `delete_elements` and `set_parameters` SHALL follow the same rules as the other commands: valid under their schema, read back equal and rejected when they are invalid.

#### Scenario: Round trip
- **WHEN** one instance of each editing command is serialized and read back
- **THEN** the validator accepts it and the value is equal

#### Scenario: Element that is not a UUID
- **WHEN** a `delete_elements` command has `abc` in its list
- **THEN** it is rejected with an error that names the list

#### Scenario: End that does not exist
- **WHEN** a `move_wire_end` command has an `end` other than `first` or `last`
- **THEN** it is rejected with an error that names `end`
