# Spec Delta

## MODIFIED Requirements

### Requirement: Base components
The library SHALL include DC, AC and pulse voltage sources, a ground, a resistor, a capacitor, an inductor, a potentiometer, a switch, a push button, a diode, an LED, NPN and PNP bipolar transistors, N-channel and P-channel MOSFETs, an operational amplifier, an oscilloscope and a multimeter.

#### Scenario: Base library
- **WHEN** the library shipped with Zener is loaded
- **THEN** `dc_source`, `ac_source`, `pulse_source`, `ground`, `resistor`, `capacitor`, `inductor`, `potentiometer`, `switch`, `push_button`, `diode`, `led`, `npn`, `pnp`, `nmos`, `pmos`, `op_amp`, `oscilloscope` and `multimeter` are resolved

#### Scenario: Pins on the grid
- **WHEN** the library shipped with Zener is loaded
- **THEN** every pin position is a multiple of 2540000 nm

## ADDED Requirements

### Requirement: Instrument descriptors
Loading SHALL fail when a descriptor lists as open or grounded a pin that it does not define, or when a signal or the test source of its instrument contains a placeholder that the descriptor does not define. The error SHALL name the file and the pin or placeholder.

#### Scenario: Unknown open pin
- **WHEN** a descriptor lists `chanel_1` as open and has no such pin
- **THEN** loading fails with an error that names the file and `chanel_1`

#### Scenario: Unknown placeholder in a signal
- **WHEN** a signal of an instrument is `{part}_1`
- **THEN** loading fails with an error that names the file and `part`

### Requirement: Load of the instruments
Each voltage input SHALL have a resistance of 10 MOhm to its reference, and the current input 10 mOhm to its common pin. Both SHALL be parameters above zero. An input connected to nothing SHALL read 0 and SHALL NOT change the circuit.

#### Scenario: Weak source
- **WHEN** a channel measures 5 V through 1 MOhm
- **THEN** it reads 4.545 V, within 1 %

#### Scenario: Measurement without ground
- **WHEN** three resistors of 1 kOhm in series are fed with 5 V and the multimeter is on both ends of the middle one
- **THEN** it reads 1.667 V, within 1 %

#### Scenario: Current
- **WHEN** the current input is in series with 1 kOhm and 5 V
- **THEN** it reads 5 mA, within 1 %

#### Scenario: Nothing connected
- **WHEN** an oscilloscope and a multimeter without wires are in a circuit that works
- **THEN** the simulation runs, both read 0 and the circuit has the same values as without them
