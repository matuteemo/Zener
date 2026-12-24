# Spec Delta

## ADDED Requirements

### Requirement: Overload display
During and after a run, the canvas SHALL mark each component with an overload, in a way that does not depend only on color. The user SHALL be able to read the limit, its maximum and the highest value.

#### Scenario: Marked component
- **WHEN** the power of a resistor exceeds its rating
- **THEN** the resistor is marked and its text shows the power reached and the maximum

#### Scenario: New run
- **WHEN** another run starts
- **THEN** the marks of the previous one disappear

#### Scenario: Neutral text
- **WHEN** an overload is described
- **THEN** the text says that the maximum is exceeded and does not say that the part is destroyed

### Requirement: Part of a component
The parameter dialog SHALL show the number of the real part of a component and its limits, or say that it has no ratings.

#### Scenario: Component with a part
- **WHEN** the dialog of an operational amplifier opens
- **THEN** it shows `LM358` and a maximum supply of 32 V

#### Scenario: Generic component
- **WHEN** the dialog of the generic LED opens
- **THEN** it says that the component has no ratings

### Requirement: Symbols of the new parts
The instrumentation amplifier SHALL have a symbol that shows its two gain pins and its reference pin, and each colored LED SHALL be drawn and lit in its color. Their references SHALL start with `U` and `D`.

#### Scenario: Placed parts
- **WHEN** an instrumentation amplifier and a blue LED are placed in an empty circuit
- **THEN** their references are `U1` and `D1`

#### Scenario: Lit LED
- **WHEN** a blue LED carries its nominal current
- **THEN** its light is blue
