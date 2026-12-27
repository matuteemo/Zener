# Spec Delta

## ADDED Requirements

### Requirement: Ground in a component descriptor
A component descriptor SHALL be able to declare that its model provides the ground. The field SHALL be optional, and a descriptor without it SHALL NOT provide the ground.

#### Scenario: Round trip
- **WHEN** a descriptor that provides the ground is written and read back
- **THEN** both descriptors are equal

#### Scenario: Earlier descriptor
- **WHEN** a descriptor without the field is read
- **THEN** it is valid and does not provide the ground
