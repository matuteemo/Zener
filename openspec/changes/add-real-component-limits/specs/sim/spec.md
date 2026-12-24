# Spec Delta

## ADDED Requirements

### Requirement: Overload detection
A live run SHALL compare the limits of its start with every step of the simulation, and report the first time that each one is exceeded, with the time and the value. It SHALL compare voltages at each step, the average current of about 10 ms and the average power of about 1 s. A limit that applies in both directions SHALL average the magnitude, so that an alternating current counts.

#### Scenario: Peak shorter than a sample
- **WHEN** a coil without a diode takes the drain of a MOSFET with a limit of 60 V above it for less than 10 ms
- **THEN** one overload is reported with a value above 60 V

#### Scenario: Slow heating
- **WHEN** a resistor of 100 Ohm with a limit of 0.125 W is fed with 5 V
- **THEN** its overload is reported between 0.5 s and 1 s after the start

#### Scenario: Short current peak
- **WHEN** a current of twice its limit lasts 1 ms
- **THEN** no overload is reported

#### Scenario: Inside the limits
- **WHEN** every value stays below its limit
- **THEN** no overload is reported

#### Scenario: Both directions
- **WHEN** a limit that applies in both directions receives a negative value above its maximum
- **THEN** the overload is reported

### Requirement: Repeated overloads
A limit that stays exceeded SHALL be reported again only when its highest value grows, and at most once every 100 ms of simulated time. The highest value of an overload SHALL be reported even if the overload has already ended.

#### Scenario: Constant overload
- **WHEN** a resistor carries twice its power for 10 s
- **THEN** its last report has a value within 5 % of the real power, and it had at most 100 reports

#### Scenario: Ended peak
- **WHEN** a voltage with a limit of 60 V rises to 100 V and falls again within 100 ms
- **THEN** its last report has a value of 100 V, within 1 %

### Requirement: Limits do not slow a run
Watching the limits SHALL NOT keep an ordinary circuit from running in real time.

#### Scenario: Fifty resistors
- **WHEN** a chain of 50 resistors with one power limit each runs in accurate mode
- **THEN** it keeps at least 95 % of real time and no sample is dropped

### Requirement: Limit that cannot be measured
When a limit refers to a signal that the circuit does not have, the worker SHALL report an error that names it, and the run SHALL continue with the other limits.

#### Scenario: Unknown signal
- **WHEN** one of two limits measures a signal that does not exist
- **THEN** an error names it and the other limit is still watched

## MODIFIED Requirements

### Requirement: Control protocol
Control messages SHALL be JSON objects sent over a local socket: `start`, `pause`, `resume`, `set_input`, `set_full_channels` and `stop` from the client, and `channels`, `overload` and `error` from the worker. Malformed, unknown or incomplete messages MUST be rejected.

#### Scenario: Round trip
- **WHEN** a valid message of any type is sent
- **THEN** the peer receives the same message

#### Scenario: Rejected message
- **WHEN** a message is not valid JSON, has an unknown type, lacks a field, has an extra one, contains a non-finite number or selects a channel with an empty name
- **THEN** it is rejected

### Requirement: Protocol version
The `start` message SHALL carry the protocol version, the netlist, the execution mode, the channel selection, the interval of the reduced channels, the names of the full-rate ones and the limits to watch. A peer that uses another version MUST be rejected.

#### Scenario: Version mismatch
- **WHEN** the worker receives a `start` message with another protocol version
- **THEN** it reports a protocol mismatch and does not simulate
