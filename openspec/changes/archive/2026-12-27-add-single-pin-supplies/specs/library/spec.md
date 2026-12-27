# Spec Delta

## MODIFIED Requirements

### Requirement: Base components
The library SHALL include DC, AC and pulse voltage sources, DC and AC supplies with one pin, a ground, a resistor, a capacitor, an inductor, a potentiometer, a switch, a push button, a diode, an LED, NPN and PNP bipolar transistors, N-channel and P-channel MOSFETs, an operational amplifier, an oscilloscope and a multimeter.

#### Scenario: Base library
- **WHEN** the library shipped with Zener is loaded
- **THEN** `dc_source`, `ac_source`, `pulse_source`, `dc_supply`, `ac_supply`, `ground`, `resistor`, `capacitor`, `inductor`, `potentiometer`, `switch`, `push_button`, `diode`, `led`, `npn`, `pnp`, `nmos`, `pmos`, `op_amp`, `oscilloscope` and `multimeter` are resolved

#### Scenario: Pins on the grid
- **WHEN** the library shipped with Zener is loaded
- **THEN** every pin position is a multiple of 2540000 nm

## ADDED Requirements

### Requirement: Single-pin supplies
The library SHALL include `dc_supply` and `ac_supply`, each with one pin. The voltage of the pin SHALL be measured against the ground, which is inside the component. Each one SHALL have the parameters, the default values and the positive parameters of the source with two pins of its kind, and SHALL provide the ground. The voltage and the amplitude SHALL accept negative values.

#### Scenario: Two supplies of an amplifier
- **WHEN** a `dc_supply` of 12 V and another one of -12 V feed one resistor of 1 kOhm each, whose other end is the ground
- **THEN** the resistors have 12 V and -12 V, within 1 %

#### Scenario: Same result as a source with two pins
- **WHEN** an `ac_supply` and an `ac_source` with its negative pin on the ground have the same parameters and equal loads
- **THEN** both loads have the same voltage at every moment, within 1 %

#### Scenario: Negative amplitude
- **WHEN** an `ac_supply` has an amplitude of -1 V and no offset
- **THEN** its voltage is negative during the first half of each cycle

#### Scenario: Internal resistance of zero
- **WHEN** the internal resistance of a supply is set to 0
- **THEN** the command is rejected without changing the circuit
