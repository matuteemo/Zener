# library Specification

## Purpose

Provides the components that a circuit can use, described as data so that adding one needs no recompilation.

## Requirements

### Requirement: Declarative components
Each component SHALL be described by one JSON file that holds its identifier, pins with their positions, parameters with default values, simulation model and, when it has them, its control and its visual behavior.

#### Scenario: Component added as a file
- **WHEN** a valid descriptor is added to the library directory and the library is loaded again
- **THEN** the component can be resolved by its identifier

### Requirement: Invalid library
Loading SHALL fail when a descriptor is invalid or two descriptors share an identifier, and the error SHALL name the file.

#### Scenario: Invalid descriptor
- **WHEN** a file of the library directory has no pins
- **THEN** loading fails with an error that names the file

#### Scenario: Unknown placeholder
- **WHEN** the simulation model of a descriptor refers to a pin or parameter that the descriptor does not define
- **THEN** loading fails with an error that names the file and the placeholder

#### Scenario: Unknown placeholder in a source name
- **WHEN** the control or the light source of a descriptor contains a placeholder that the descriptor does not define
- **THEN** loading fails with an error that names the file and the placeholder

#### Scenario: Repeated pin
- **WHEN** a descriptor has two pins with the same name
- **THEN** loading fails with an error that names the file and the pin

#### Scenario: Nominal current that is not positive
- **WHEN** a descriptor declares a nominal current of 0 or below
- **THEN** loading fails with an error that names the file and `nominal_current`

#### Scenario: Repeated identifier
- **WHEN** two files define the same identifier
- **THEN** loading fails with an error that names the identifier and one of the files

### Requirement: Component resolution
The library SHALL resolve an identifier to its descriptor and report an unknown identifier as not found.

#### Scenario: Unknown identifier
- **WHEN** an identifier that no descriptor defines is resolved
- **THEN** the result is empty and nothing fails

### Requirement: Base components
The library SHALL include a DC voltage source, a resistor, a switch, an LED and a ground.

#### Scenario: Base library
- **WHEN** the library shipped with Zener is loaded
- **THEN** `dc_source`, `resistor`, `switch`, `led` and `ground` are resolved

#### Scenario: Pins on the grid
- **WHEN** the library shipped with Zener is loaded
- **THEN** every pin position is a multiple of 2540000 nm

### Requirement: Light output
A component that emits light SHALL declare its nominal current. Its brightness SHALL be its forward current divided by the nominal current, limited to the range from 0 to 1.

#### Scenario: Half of the nominal current
- **WHEN** an LED with a nominal current of 20 mA carries 10 mA
- **THEN** its brightness is 0.5

#### Scenario: Current outside the range
- **WHEN** that LED carries 40 mA, and then 5 mA in reverse
- **THEN** its brightness is 1, and then 0
