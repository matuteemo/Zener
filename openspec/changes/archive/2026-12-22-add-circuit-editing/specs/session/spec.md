# Spec Delta

## ADDED Requirements

### Requirement: Circuit editing
The session SHALL execute the editing commands and publish that the circuit changed.

#### Scenario: Edit during a run
- **WHEN** an element is moved, deleted or gets new parameters while the simulation is running or paused
- **THEN** the command is rejected with the code `simulation_active`

#### Scenario: Unknown element
- **WHEN** an editing command names an element that the circuit does not have
- **THEN** it is rejected with the code `unknown_element`

#### Scenario: Invalid value
- **WHEN** a component gets a parameter that it does not have or a value that it does not allow
- **THEN** the command is rejected with the code `invalid_component`

#### Scenario: Movement out of range
- **WHEN** a movement takes an element outside the range of the coordinates
- **THEN** it is rejected with the code `invalid_circuit`

#### Scenario: Deleted switch
- **WHEN** a switch is deleted
- **THEN** the simulation query no longer reports its position

#### Scenario: Nominal current of a component
- **WHEN** the nominal current of an LED changes from 20 mA to 40 mA and the LED carries the same current as before
- **THEN** its brightness is half of what it was
