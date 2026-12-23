# Spec Delta

## ADDED Requirements

### Requirement: Current source in a component descriptor
A component descriptor SHALL be able to declare an optional `current` source text naming the element that measures its current. Descriptors with or without `current` SHALL conform to the schema and round-trip losslessly.

#### Scenario: Round trip with current
- **WHEN** a component descriptor with `current` set to `V{ref}_sense` is serialized and read back
- **THEN** the validator accepts it and the value is equal

#### Scenario: Descriptor without current
- **WHEN** a component descriptor omits `current`
- **THEN** the validator accepts it and reading it back leaves `current` empty
