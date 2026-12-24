# Spec Delta

## ADDED Requirements

### Requirement: Instrumentation amplifier
The instrumentation amplifier SHALL amplify the difference between its inputs and add the voltage of its reference pin. Its gain SHALL be 1 plus 49.4 kOhm divided by the resistor between its two gain pins, and 1 when they are open. Its default values SHALL be those of an AD620.

#### Scenario: Gain without a resistor
- **WHEN** its gain pins are open and it receives a sine of 5 V and 20 Hz with supplies of 15 V and -15 V
- **THEN** its gain is 1, within 0.2 %

#### Scenario: Gain with a resistor
- **WHEN** the resistor is 5489 Ohm, 499 Ohm and 49.45 Ohm
- **THEN** its gain is 10, 100 and 1000, within 0.5 %

#### Scenario: Common voltage
- **WHEN** both inputs rise 2 V together with a gain of 100
- **THEN** its output changes less than 10 mV

#### Scenario: Bridge
- **WHEN** it amplifies by 100 a bridge fed with 5 V, with three resistors of 350 Ohm and one of 351 Ohm
- **THEN** its output is 100 times the difference of the bridge, within 5 mV

#### Scenario: Limits of its output
- **WHEN** its output should exceed supplies of 15 V and -15 V, with a load of 10 kOhm
- **THEN** it stays between 13.6 V and 14 V on the positive side, and between -13.8 V and -14 V on the negative one

#### Scenario: Weak reference
- **WHEN** a divider of two resistors of 10 kOhm on 5 V feeds its reference pin, with a gain of 100, an input of 0.1 V and a single supply of 5 V
- **THEN** the reference pin is above 2.9 V instead of at 2.5 V

#### Scenario: Bandwidth
- **WHEN** it amplifies a sine of 1 mV and 12 kHz by 1000 with steps of 1 us
- **THEN** its gain is 707, within 2 %

### Requirement: LEDs by color
The library SHALL have a red, a yellow, a green, a blue and a white LED, each with the typical forward voltage of a real part.

#### Scenario: Forward voltage
- **WHEN** the red LED carries 20 mA, the yellow one 10 mA, and the green, blue and white ones 20 mA
- **THEN** they have 1.85 V, 1.95 V, 3.3 V, 3.3 V and 3.3 V, within 2 %

#### Scenario: Low supply
- **WHEN** a red LED and a blue one are each fed from 3.3 V through 100 Ohm
- **THEN** the red one carries more than three times the current of the blue one

### Requirement: Breakdown of the transistors
A MOSFET SHALL conduct above its breakdown voltage between drain and source, and a bipolar transistor above that of its base and emitter in reverse. Both SHALL be parameters above zero.

#### Scenario: Coil without a diode
- **WHEN** an N-channel MOSFET switches off a coil of 100 mH and 100 Ohm fed with 12 V
- **THEN** its drain reaches between 65 V and 75 V, and the simulation continues

#### Scenario: Reversed base
- **WHEN** -12 V reach the base of a default NPN through 1 kOhm, with its emitter at ground
- **THEN** its base is between -6 V and -7 V

#### Scenario: Reversed base of a PNP
- **WHEN** 12 V reach the base of a default PNP through 1 kOhm, with its emitter at ground
- **THEN** its base is between 5 V and 6 V

### Requirement: Limits of the shipped parts
The resistor, the capacitor, the diode, the colored LEDs, the transistors and both amplifiers SHALL declare absolute maximums. Those with a real part SHALL also name it, its pads and the origin of its values. The power of the resistor and the voltage of the capacitor SHALL be parameters.

#### Scenario: Declared parts
- **WHEN** each of those components is resolved
- **THEN** it has at least one limit, and its part, when it has one, has a number, a package, a data sheet and one pad for each pin

#### Scenario: Generic component
- **WHEN** the generic LED is resolved
- **THEN** it has no part and no limits

### Requirement: Invalid part data
Loading SHALL fail when a limit has neither pins nor a vector, or has both, when its pins are not exactly two, when it has neither a maximum nor a parameter for it, or has both, when its maximum is not above zero, or when a limit, a pad or a tolerance names a pin, parameter or placeholder that the descriptor does not define. The error SHALL name the file and the element.

#### Scenario: Limit without a measurement
- **WHEN** a limit has a maximum but no pins and no vector
- **THEN** loading fails with an error that names the file and the limit

#### Scenario: Limit with one pin
- **WHEN** a limit names only one pin
- **THEN** loading fails with an error that names the file and the limit

#### Scenario: Maximum of zero
- **WHEN** a limit has a maximum of 0
- **THEN** loading fails with an error that names the file and the limit

#### Scenario: Unknown pin
- **WHEN** a pad or a limit names the pin `colector`, which the descriptor does not have
- **THEN** loading fails with an error that names the file and `colector`

#### Scenario: Unknown parameter
- **WHEN** a tolerance or a maximum names the parameter `resistence`, which the descriptor does not have
- **THEN** loading fails with an error that names the file and `resistence`

## MODIFIED Requirements

### Requirement: Operational amplifier
The operational amplifier SHALL have two inputs, one output and two supply pins, and the default values of an LM358. Its output SHALL stay between its supplies, with a drop to each one and a limited current. Its gain, bandwidth, slew rate, offset, resistances, output drops, output currents and quiescent current SHALL be independent parameters. The current that its output delivers SHALL come from its positive supply, and the current that it takes SHALL go to its negative supply.

#### Scenario: Inverting amplifier
- **WHEN** it amplifies a sine of 0.1 V and 100 Hz by -10 with supplies of 9 V and -9 V
- **THEN** the output has 2 V from peak to peak, within 1 %

#### Scenario: Saturation
- **WHEN** the input of that amplifier is a sine of 5 V
- **THEN** the output is limited between 7.5 V and 8 V on the positive side, and between -8 V and -8.5 V on the negative one

#### Scenario: Bandwidth
- **WHEN** an amplifier with a gain of 101 and a gain-bandwidth product of 100 kHz amplifies a sine of 100 Hz and another one of 990 Hz
- **THEN** its gain is 100.5 for the first and 71.4 for the second, within 1.5 %

#### Scenario: Bandwidth of a follower
- **WHEN** a follower with a gain-bandwidth product of 1 kHz receives a sine of 1 kHz
- **THEN** the amplitude of its output is 0.707 times that of its input, within 1.5 %

#### Scenario: Slew rate
- **WHEN** a follower with a slew rate of 5 V/ms receives a step from 0 V to 5 V
- **THEN** its output rises at 5 V/ms between 0.5 V and 4.5 V, within 5 %

#### Scenario: Ideal amplifier
- **WHEN** the gain, the bandwidth and the slew rate are 1e9, the offset, the output drops and the quiescent current are 0, the output currents are 1000 A and the output resistance is 1 mOhm, in an inverting amplifier of -10 at 1 kHz
- **THEN** the simulation runs and its gain is -10, within 0.1 %

#### Scenario: Output that delivers current
- **WHEN** a follower with supplies of 9 V and -9 V and a load of 1 kOhm receives 5 V
- **THEN** the positive supply delivers 5.35 mA and the negative one 0.35 mA, within 50 uA

#### Scenario: Output that takes current
- **WHEN** that follower receives -5 V
- **THEN** the negative supply carries 5.35 mA and the positive one 0.35 mA, within 50 uA

#### Scenario: Supply with internal resistance
- **WHEN** that follower receives 5 V and its positive supply has an internal resistance of 100 ohm
- **THEN** the positive supply pin has 8.46 V, within 10 mV, and the output has 5 V, within 1 %

#### Scenario: Relaxation oscillator
- **WHEN** it forms a relaxation oscillator with 10 kOhm, 1 uF and a feedback divider of two equal resistors
- **THEN** it starts by itself and oscillates at 45.5 Hz, within 2 %

#### Scenario: Output near a supply of 5 V
- **WHEN** a follower with a single supply of 5 V and a load of 2 kOhm receives 4.8 V
- **THEN** its output is between 3.5 V and 4 V

#### Scenario: Shorted output
- **WHEN** that follower has its output joined to ground
- **THEN** it delivers between 30 mA and 60 mA

#### Scenario: Output that takes current near ground
- **WHEN** that follower receives 50 mV and a resistor of 1 kOhm joins its output to 5 V
- **THEN** its output is between 0.5 V and 1 V

#### Scenario: Comparator
- **WHEN** it compares, without feedback and with a single supply of 12 V, a square wave of 0 V and 9 V with 6 V
- **THEN** the simulation runs, and its output alternates between less than 0.1 V and more than 10 V
