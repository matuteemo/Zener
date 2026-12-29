# contracts Specification

## Purpose

Defines the data formats that every Zener module, client and test shares: commands, circuits and component descriptors, with one validation rule set for all of them.

## Requirements

### Requirement: Schemas are the source of the formats
Every command, circuit and component descriptor that Zener writes SHALL be valid JSON under the schemas in `specs/schemas/`.

#### Scenario: Serialized output conforms
- **WHEN** one instance of every command, a circuit and a component descriptor are serialized
- **THEN** an independent JSON Schema validator accepts each of them

### Requirement: Lossless round trip
Reading a serialized command, circuit or component descriptor SHALL give back an equal value.

#### Scenario: Coordinates beyond the precision of a double
- **WHEN** a command with the coordinate 9007199254740993 nm is serialized and read back
- **THEN** the coordinate is still 9007199254740993

### Requirement: Invalid input is rejected
Reading SHALL reject JSON with a missing field, an unknown field, a wrong type or an unknown command type, and name the offending field.

#### Scenario: Missing field
- **WHEN** a `place_component` command has no `reference`
- **THEN** it is rejected with an error that names `reference`

#### Scenario: Unknown field
- **WHEN** a command contains a field that its schema does not define
- **THEN** it is rejected with an error that names that field

#### Scenario: Unknown command
- **WHEN** a command has a `type` that no schema defines
- **THEN** it is rejected with an error that names the type

#### Scenario: List of commands
- **WHEN** a JSON array of commands is read and one of them is invalid
- **THEN** the whole list is rejected with an error that names the offending field

### Requirement: Invalid values are not written
Writing SHALL reject a value that its schema does not allow, and name the offending field.

#### Scenario: Value that is not finite
- **WHEN** a command with a parameter equal to NaN or infinity is serialized
- **THEN** it is rejected with an error that names the parameter

### Requirement: Placeholders
The texts for SPICE of a component descriptor SHALL accept the placeholders `{ref}`, `{pin.NAME}` and `{param.NAME}`. Replacing them SHALL fail for a placeholder that has no value or no closing brace, and the error SHALL name it.

#### Scenario: Replacement
- **WHEN** the placeholders of `R{ref} {pin.1} {pin.2} {param.resistance}` are replaced for the reference `R1`, the nodes `1` and `0` and the resistance `220`
- **THEN** the result is `RR1 1 0 220`

#### Scenario: Placeholder without a value
- **WHEN** a text contains `{pin.3}` and there is no value for it
- **THEN** the replacement fails with an error that names `pin.3`

#### Scenario: Placeholder without a closing brace
- **WHEN** the text `R{ref` is replaced
- **THEN** the replacement fails with an error that names `{ref`

### Requirement: Units
Coordinates SHALL be integers in nanometers. Physical quantities SHALL be finite numbers in SI units without prefixes.

#### Scenario: Fractional coordinate
- **WHEN** a command has the coordinate 2.5
- **THEN** it is rejected

#### Scenario: Coordinate out of range
- **WHEN** a command has the coordinate 9223372036854775808, which does not fit in 64 bits with sign
- **THEN** it is rejected with an error that names the coordinate

### Requirement: Rotation
A rotation SHALL be 0, 90, 180 or 270 degrees.

#### Scenario: Other angle
- **WHEN** a `place_component` command has a rotation of 45 or 360
- **THEN** it is rejected with an error that names `rotation`

### Requirement: Identity comes from the command
A command that creates an element SHALL carry the UUID of that element, so that replaying the same commands produces the same circuit.

#### Scenario: Replay
- **WHEN** the same list of commands is applied to two empty circuits
- **THEN** both circuits serialize to identical text

#### Scenario: Identifier that is not a UUID
- **WHEN** a `place_component` command has the `id` `abc`
- **THEN** it is rejected with an error that names `id`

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

### Requirement: Positive parameters
A component descriptor SHALL be able to list the parameters that must be above zero.

#### Scenario: Descriptor without the list
- **WHEN** a descriptor does not have the list
- **THEN** it is valid and its parameters accept any finite number

### Requirement: Current source in a component descriptor
A component descriptor SHALL be able to declare an optional `current` source text naming the element that measures its current. Descriptors with or without `current` SHALL conform to the schema and round-trip losslessly.

#### Scenario: Round trip with current
- **WHEN** a component descriptor with `current` set to `V{ref}_sense` is serialized and read back
- **THEN** the validator accepts it and the value is equal

#### Scenario: Descriptor without current
- **WHEN** a component descriptor omits `current`
- **THEN** the validator accepts it and reading it back leaves `current` empty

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

### Requirement: Real part in a component descriptor
A component descriptor SHALL be able to declare its real part, the limits of that part, the relative tolerance of its parameters, the number and electrical type of the pad of each pin, and the origin of its values.

#### Scenario: Round trip with part data
- **WHEN** a descriptor with all those fields is serialized and read back
- **THEN** the validator accepts it and the value is equal

#### Scenario: Descriptor without part data
- **WHEN** a descriptor omits those fields
- **THEN** it is valid

#### Scenario: Unknown electrical type
- **WHEN** a pad has the type `supply`, which is not in the list
- **THEN** the descriptor is rejected with an error that names the field

### Requirement: Anti-alias settings
The spectrum settings of an oscilloscope SHALL carry whether the anti-alias filter is on and its oversampling factor, in the circuit and in `configure_oscilloscope`. Both fields SHALL be required, as the other spectrum settings are.

#### Scenario: Round trip with the filter
- **WHEN** a `configure_oscilloscope` command and a circuit, both with the filter on and a factor of 8, are serialized and read back
- **THEN** the validator accepts them and the values are equal

#### Scenario: Missing factor
- **WHEN** the spectrum settings omit the oversampling factor
- **THEN** they are rejected with an error that names `oversampling`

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

### Requirement: Ground in a component descriptor
A component descriptor SHALL be able to declare that its model provides the ground. The field SHALL be optional, and a descriptor without it SHALL NOT provide the ground.

#### Scenario: Round trip
- **WHEN** a descriptor that provides the ground is written and read back
- **THEN** both descriptors are equal

#### Scenario: Earlier descriptor
- **WHEN** a descriptor without the field is read
- **THEN** it is valid and does not provide the ground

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
