# Spec Delta

## MODIFIED Requirements

### Requirement: Live analysis settings
The netlist SHALL request a transient of 1000000 s with a maximum step of 20 us, and SHALL NOT make the simulator accumulate its history in memory. It SHALL use an integration method that does not add an oscillation that the circuit does not have.

#### Scenario: Analysis line
- **WHEN** a circuit is compiled
- **THEN** the netlist contains `.tran 20u 1e6 0 20u`, `.save none` and `.options method=gear`

#### Scenario: Coil switched off
- **WHEN** a switch cuts the current of a coil of 0.1 H in series with 100 Ohm, without a diode
- **THEN** the voltage of the coil is below 1 mV after 1 ms, and the simulation continues

## ADDED Requirements

### Requirement: Reference changes
The command `set_parameters` SHALL optionally change the reference of a component and the offset of its text. A new reference SHALL follow the rules of a placed component, and a rejected command SHALL change nothing.

#### Scenario: Letter case changed
- **WHEN** the reference `R1` changes to `r1` in a circuit where no other component has it
- **THEN** the component has the reference `r1`

#### Scenario: Reference of another component
- **WHEN** the reference of `R1` changes to `r2` in a circuit that has `R2`
- **THEN** the change is rejected and `R1` keeps its reference and parameters
