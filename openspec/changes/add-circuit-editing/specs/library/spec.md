# Spec Delta

## ADDED Requirements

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
