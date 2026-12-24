# Spec Delta

## MODIFIED Requirements

### Requirement: Live analysis settings
The netlist SHALL request a transient of 1000000 s with a maximum step of 20 us, or a smaller one when it is requested, and SHALL NOT make the simulator accumulate its history in memory. It SHALL use an integration method that does not add an oscillation that the circuit does not have.

#### Scenario: Analysis line
- **WHEN** a circuit is compiled
- **THEN** the netlist contains `.tran 20u 1e6 0 20u`, `.save none` and `.options method=gear`

#### Scenario: Smaller step
- **WHEN** a circuit is compiled with a maximum step of 5 us
- **THEN** no step of its simulation is longer than 5 us

#### Scenario: Coil switched off
- **WHEN** a switch cuts the current of a coil of 0.1 H in series with 100 Ohm, without a diode
- **THEN** the voltage of the coil is below 1 mV after 1 ms, and the simulation continues

### Requirement: Circuits that cannot be simulated
Compilation SHALL fail for a circuit without ground, with only grounds or with an unconnected pin, and the error SHALL describe the cause. A pin is unconnected when its net has no other pin. Pins that their descriptor allows to stay unconnected SHALL NOT fail.

#### Scenario: No ground
- **WHEN** a circuit without a ground component is compiled
- **THEN** compilation fails with an error that mentions the missing ground

#### Scenario: Only grounds
- **WHEN** a circuit whose components are all grounds is compiled
- **THEN** compilation fails with an error that says there is nothing to simulate

#### Scenario: Unconnected pin
- **WHEN** a pin of `R1` is connected to nothing
- **THEN** compilation fails with an error that names `R1` and the pin

#### Scenario: Wire that reaches no other pin
- **WHEN** a wire starts at a pin of `R1` and reaches no other pin
- **THEN** compilation fails with an error that names `R1` and the pin

#### Scenario: Open pin of an instrument
- **WHEN** the second channel of an oscilloscope is connected to nothing
- **THEN** the circuit compiles and that pin has a node of its own

#### Scenario: Reference of an instrument
- **WHEN** the reference of an oscilloscope is connected to nothing
- **THEN** the circuit compiles and that pin is on the node `0`

## ADDED Requirements

### Requirement: Settings of the instruments
The circuit SHALL keep the settings of each instrument with its component. When a component is deleted, the channels that observe it SHALL return to their wired pin.

#### Scenario: Instrument moved
- **WHEN** a configured oscilloscope is moved
- **THEN** it keeps its settings

#### Scenario: Observed component deleted
- **WHEN** a channel observes the net of a pin of `R1` and `R1` is deleted
- **THEN** the channel observes its own pin
