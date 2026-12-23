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

### Requirement: Real components
The shipped source SHALL have an internal resistance, the switch a resistance when closed, and the LED a saturation current, an emission coefficient, a series resistance and a nominal current. Each one SHALL be a parameter with a default value above zero.

#### Scenario: Shorted source
- **WHEN** a wire joins both pins of a 5 V source with an internal resistance of 0.5 ohm and the circuit is simulated
- **THEN** the source delivers 10 A, within 1 %

#### Scenario: Closed switch
- **WHEN** a closed switch with a resistance of 100 ohm joins a 5 V source of 0.1 ohm to a resistor of 100 ohm
- **THEN** the resistor has 2.5 V, within 1 %

#### Scenario: Series resistance of the LED
- **WHEN** the series resistance of the LED of the sample circuit rises from 2 to 200 ohm
- **THEN** its current falls

#### Scenario: Default values
- **WHEN** the sample circuit is simulated with the default values and its switch closed
- **THEN** the LED current is still within 1 % of 12.75 mA

### Requirement: List of positive parameters
Loading SHALL fail when a descriptor lists as positive a parameter that it does not define, or one whose default value is not above zero. The error SHALL name the file and the parameter.

#### Scenario: Unknown parameter in the list
- **WHEN** a descriptor lists `resistence` as positive and has no such parameter
- **THEN** loading fails with an error that names the file and `resistence`

#### Scenario: Default value of zero
- **WHEN** a descriptor lists as positive a parameter whose default value is 0
- **THEN** loading fails with an error that names the file and the parameter

### Requirement: Measured current
A component SHALL be able to declare the source of its model that measures its current. The current SHALL be positive when it flows through the component from its first pin to its second. The shipped source, resistor, switch and LED SHALL declare it, and the ground SHALL NOT.

#### Scenario: Same current in a series circuit
- **WHEN** the sample circuit runs with its switch closed
- **THEN** the currents of the switch, the resistor and the LED are 12.75 mA and the current of the source is -12.75 mA, within 1 %

#### Scenario: Unknown placeholder
- **WHEN** the current source of a descriptor contains a placeholder that the descriptor does not define
- **THEN** loading fails with an error that names the file and the placeholder
