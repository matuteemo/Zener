# Spec Delta

## ADDED Requirements

### Requirement: Signal samples
The session SHALL return the recent samples of the voltage of a net, in volts against the ground, or of the current of a component, in amperes. The samples SHALL cover the latest 5 seconds of simulated time, with at most 500 of them, in increasing order of time and ending with the latest value received. The query SHALL NOT change the circuit or the simulation.

#### Scenario: Current of the sample circuit
- **WHEN** the switch of the sample circuit is closed during a run
- **THEN** the samples of the LED current go from below 0.1 mA to 12.75 mA, within 1 %

#### Scenario: Voltage of a net
- **WHEN** the sample circuit runs with its switch open
- **THEN** the samples of the net of the positive pin of the source are 5 V, within 1 %

#### Scenario: Long run
- **WHEN** a run passes 5 seconds of simulated time
- **THEN** there are at most 500 samples, none is more than 5 seconds older than the latest one, and they span at least 4.9 seconds

#### Scenario: Signal chosen during a run
- **WHEN** a signal is queried for the first time after one second of a run
- **THEN** its samples start before the first 20 ms of the run

#### Scenario: Paused
- **WHEN** a simulation is paused
- **THEN** the samples can still be read and do not change

#### Scenario: Not simulating
- **WHEN** the simulation is stopped or failed
- **THEN** a known signal has no samples

#### Scenario: New run
- **WHEN** a simulation is started again
- **THEN** no sample of the previous run is returned

#### Scenario: UUID in another letter case
- **WHEN** a current is queried with the UUID of its component in upper case and the circuit has it in lower case
- **THEN** its samples are returned

#### Scenario: Unknown signal
- **WHEN** the query names a net or a component that the circuit does not have, the net of the ground, or a component that measures no current
- **THEN** the query reports that the signal does not exist, in any simulation state
