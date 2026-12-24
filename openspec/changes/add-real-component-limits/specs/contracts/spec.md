# Spec Delta

## ADDED Requirements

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
