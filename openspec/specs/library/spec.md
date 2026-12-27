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
The library SHALL include DC, AC and pulse voltage sources, DC and AC supplies with one pin, a ground, a resistor, a capacitor, an inductor, a potentiometer, a switch, a push button, a diode, an LED, NPN and PNP bipolar transistors, N-channel and P-channel MOSFETs, an operational amplifier, an oscilloscope and a multimeter.

#### Scenario: Base library
- **WHEN** the library shipped with Zener is loaded
- **THEN** `dc_source`, `ac_source`, `pulse_source`, `dc_supply`, `ac_supply`, `ground`, `resistor`, `capacitor`, `inductor`, `potentiometer`, `switch`, `push_button`, `diode`, `led`, `npn`, `pnp`, `nmos`, `pmos`, `op_amp`, `oscilloscope` and `multimeter` are resolved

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
A component SHALL be able to declare the source of its model that measures its current. The current SHALL be positive when it flows through the component from its first pin to its second. Every shipped component with two pins SHALL declare it, and the others SHALL NOT.

#### Scenario: Same current in a series circuit
- **WHEN** the sample circuit runs with its switch closed
- **THEN** the currents of the switch, the resistor and the LED are 12.75 mA and the current of the source is -12.75 mA, within 1 %

#### Scenario: Unknown placeholder
- **WHEN** the current source of a descriptor contains a placeholder that the descriptor does not define
- **THEN** loading fails with an error that names the file and the placeholder

### Requirement: Wiper placeholder
Loading SHALL fail when the wiper source of a descriptor contains a placeholder that the descriptor does not define, and the error SHALL name the file and the placeholder.

#### Scenario: Unknown placeholder in the wiper
- **WHEN** a descriptor has `wiper` set to `V{part}_control`
- **THEN** loading fails with an error that names the file and `part`

### Requirement: Power-on
The voltage of the DC source SHALL be 0 when a run starts and reach its value after 100 us.

#### Scenario: Capacitor charged from the start
- **WHEN** a 5 V source charges 100 uF through 10 kOhm from the start of a run
- **THEN** the capacitor has 3.16 V after 1 s, within 1 %

### Requirement: Passive components
The capacitor SHALL have a leakage resistance and the inductor a series resistance. These values, the capacitance and the inductance SHALL be parameters above zero.

#### Scenario: Capacitors in series
- **WHEN** two equal capacitors in series are connected to a 5 V source
- **THEN** the simulation runs and their common node has 2.5 V, within 1 %

#### Scenario: Current of an inductor
- **WHEN** a 5 V source with 1 mOhm feeds 1 H with 1 Ohm in series with 99 Ohm
- **THEN** the current is 31.6 mA after 10 ms, within 1 %

### Requirement: Time-varying sources
The AC source SHALL give a sine with an amplitude, a frequency and an offset. The pulse source SHALL alternate between a high and a low voltage, each for its own time, starting with the high one. Both SHALL have an internal resistance. The frequency, both times and the resistance SHALL be above zero.

#### Scenario: Filtered sine
- **WHEN** a sine of 1 V and 1 kHz feeds a low-pass filter of 1 kOhm and 100 nF
- **THEN** the output has an amplitude of 0.847 V, within 1 %

#### Scenario: Pulses
- **WHEN** a pulse source with its default values feeds a resistor of 1 kOhm
- **THEN** the resistor has 5 V at 0.25 s, 0 V at 0.75 s and 5 V at 1.25 s, within 50 mV

### Requirement: Diode
The diode SHALL conduct from anode to cathode, and block in the other direction up to its breakdown voltage.

#### Scenario: Forward
- **WHEN** a 5 V source feeds the diode through 1 kOhm
- **THEN** the diode has between 0.6 V and 0.7 V

#### Scenario: Diode curve
- **WHEN** the default diode carries 1 uA, 1 mA and 100 mA
- **THEN** its voltage is 0.275 V, 0.618 V and 0.915 V, within 1 %: the typical curve of its data sheet

#### Scenario: Ideal diode
- **WHEN** a diode with an emission coefficient of 0.05 and a series resistance of 1 mOhm rectifies a sine of 5 V and 50 Hz on 1 kOhm
- **THEN** the peak of the output is within 1 % of 5 V, and with the default values it is between 4.2 V and 4.4 V

#### Scenario: Reverse
- **WHEN** that diode is reversed
- **THEN** its current is below 1 uA

#### Scenario: Breakdown
- **WHEN** a reversed diode with a breakdown voltage of 5.1 V is fed from 12 V through 1 kOhm
- **THEN** it holds between 5.1 V and 6 V

### Requirement: Transistors
The bipolar transistors and the MOSFETs SHALL amplify and switch. The threshold voltage SHALL be a value above zero for both types of MOSFET.

#### Scenario: NPN curves
- **WHEN** a default NPN works with 5 V on its collector and about 1 mA, 10 mA and 100 mA of collector current
- **THEN** its current gain is 230 and 222 within 3 %, and 160 within 5 %, and its base voltage is 0.67 V, 0.73 V and 0.80 V within 10 mV: the typical curves of its data sheet

#### Scenario: PNP curves
- **WHEN** a default PNP works with 1 V between its emitter and its collector and about 0.1 mA, 1 mA and 10 mA of collector current
- **THEN** its current gain is 110 within 5 %, and 126 and 138 within 3 %, and its base voltage is 0.60 V, 0.66 V and 0.725 V within 10 mV: the base leakage lowers the gain at low current, as in the typical curves of its data sheet

#### Scenario: Origin of the model values
- **WHEN** the sources of the diode, the NPN or the PNP are read
- **THEN** the origin of its model values is a fit made for Zener, not the model of a manufacturer

#### Scenario: Ideal current gain
- **WHEN** an NPN or a PNP has an Early voltage of 1 GV and a knee current of 1 kA, and the PNP has a leakage current of 1e-30 A
- **THEN** its collector current is its current gain multiplied by its base current, within 1 %, for base currents from 5 uA to 500 uA

#### Scenario: Common-emitter amplifier
- **WHEN** an NPN stage with 2.2 kOhm at the collector and 470 Ohm at the emitter amplifies a sine of 50 mV and 1 kHz
- **THEN** its voltage gain is between 4.4 and 4.7

#### Scenario: Saturated transistors
- **WHEN** an NPN or a PNP switches a load of 220 Ohm from 5 V with a base resistor of 10 kOhm
- **THEN** less than 0.3 V remains between its collector and its emitter

#### Scenario: MOSFET as a switch
- **WHEN** an N-channel MOSFET switches a load of 220 Ohm from 5 V and its gate goes from 0 V to 5 V
- **THEN** its drain goes from above 4.9 V to below 0.1 V

#### Scenario: P-channel MOSFET as a switch
- **WHEN** a P-channel MOSFET feeds a load of 220 Ohm from 5 V and its gate goes from 0 V to 5 V
- **THEN** the voltage of the load goes from above 4.8 V to below 0.1 V

#### Scenario: Square law
- **WHEN** a MOSFET without drain resistance works in saturation with 10 V between drain and source and 0.9 V above its threshold
- **THEN** its current is half its transconductance multiplied by 0.81 and by the effect of the channel length, within 1 %

#### Scenario: On resistance
- **WHEN** the default MOSFETs carry 200 mA with 10 V between gate and source
- **THEN** the N-channel one has 1.5 Ohm and the P-channel one 3.6 Ohm, within 5 %

#### Scenario: Blocked below the threshold
- **WHEN** a MOSFET has 1.5 V between gate and source
- **THEN** its drain current is below 1 uA

#### Scenario: Body diode
- **WHEN** a blocked N-channel MOSFET is fed from source to drain
- **THEN** it conducts with a drop between 0.6 V and 0.8 V

#### Scenario: Astable oscillator
- **WHEN** two NPN transistors form an astable circuit with 47 kOhm and 10 uF on each side
- **THEN** it starts by itself and oscillates at 1.53 Hz, within 5 %

### Requirement: Push button and potentiometer
The push button SHALL have the same electrical behavior as the switch. The resistance between the first pin and the wiper of a potentiometer SHALL be its total resistance multiplied by its position, and the rest SHALL be between the wiper and the last pin. Neither part SHALL be below 1 Ohm.

#### Scenario: Divider
- **WHEN** a potentiometer joins 5 V to ground and its position is 0.25
- **THEN** its wiper has 3.75 V, within 1 %

#### Scenario: End of the travel
- **WHEN** the wiper reaches an end while it is joined to one of the outer pins
- **THEN** the simulation continues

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
