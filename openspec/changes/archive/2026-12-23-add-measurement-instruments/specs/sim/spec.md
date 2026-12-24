# Spec Delta

## MODIFIED Requirements

### Requirement: Control protocol
Control messages SHALL be JSON objects sent over a local socket: `start`, `pause`, `resume`, `set_input`, `set_full_channels` and `stop` from the client, and `channels` and `error` from the worker. Malformed, unknown or incomplete messages MUST be rejected.

#### Scenario: Round trip
- **WHEN** a valid message of any type is sent
- **THEN** the peer receives the same message

#### Scenario: Rejected message
- **WHEN** a message is not valid JSON, has an unknown type, lacks a field, has an extra one, contains a non-finite number or selects a channel with an empty name
- **THEN** it is rejected

### Requirement: Protocol version
The `start` message SHALL carry the protocol version, the netlist, the execution mode, the channel selection, the interval of the reduced channels and the names of the full-rate ones. A peer that uses another version MUST be rejected.

#### Scenario: Version mismatch
- **WHEN** the worker receives a `start` message with another protocol version
- **THEN** it reports a protocol mismatch and does not simulate

## ADDED Requirements

### Requirement: Reduced channels
With an interval above 0, a live run SHALL stream the first sample of each interval of every selected channel, and every sample of the full-rate channels. With an interval of 0 it SHALL stream every sample.

#### Scenario: Both rates
- **WHEN** a run has an interval of 10 ms and one full-rate channel
- **THEN** that channel has a sample for each step and the others have one for each 10 ms

#### Scenario: Large circuit
- **WHEN** a chain of 50 resistors runs with an interval of 10 ms and two full-rate channels, and the client reads every 16 ms
- **THEN** no sample is dropped

### Requirement: Full-rate channels during a run
The client SHALL be able to replace the list of full-rate channels during a run, without restarting or pausing it.

#### Scenario: Another channel
- **WHEN** the list changes from one channel to another during a run
- **THEN** the second one has a sample for each step from then on, and the first one has one for each interval

#### Scenario: Unknown channel
- **WHEN** the new list contains a name that the circuit does not have
- **THEN** an error that names it is reported and the run continues
