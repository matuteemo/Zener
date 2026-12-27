# Spec Delta

## ADDED Requirements

### Requirement: Symbols of the supplies
Each supply with one pin SHALL be drawn as a circle with a single lead that ends at its pin. The DC supply SHALL show a line over three dots inside the circle, and the AC supply a sine wave. Both marks SHALL stay upright in every rotation, and only the lead SHALL turn. Their references SHALL start with `V`.

#### Scenario: Placed supplies
- **WHEN** a DC supply and an AC supply are placed in an empty circuit
- **THEN** their references are `V1` and `V2`, and their symbols are different from each other and from those of the sources with two pins

#### Scenario: Upright marks
- **WHEN** a DC supply is drawn with its lead pointing up
- **THEN** the line inside the circle is still over the three dots

### Requirement: Value of a supply
The canvas SHALL show the value of each supply with one pin outside its symbol and away from its lead, upright in every rotation. A DC supply SHALL show its voltage, with a `+` when it is above zero. An AC supply SHALL show its amplitude and its frequency. The reference SHALL also be shown, and the two texts SHALL NOT overlap in their automatic places.

#### Scenario: Both polarities
- **WHEN** the circuit has a DC supply of 12 V and another one of -12 V
- **THEN** the canvas shows `+12 V` next to the first and `-12 V` next to the second

#### Scenario: AC supply
- **WHEN** an AC supply has an amplitude of 1 V and a frequency of 100 Hz
- **THEN** the canvas shows `1 V 100 Hz` next to it

#### Scenario: Voltage of zero
- **WHEN** a DC supply has a voltage of 0 V
- **THEN** the canvas shows `0 V`, without a sign

#### Scenario: Value edited
- **WHEN** the user opens a DC supply with a double click, writes `-5` in `Voltage (V)` and accepts
- **THEN** one `set_parameters` command gives the voltage, and the canvas shows `-5 V`

#### Scenario: Rotated supply
- **WHEN** a DC supply is drawn in its four rotations
- **THEN** its value is horizontal and does not touch the symbol or the lead
