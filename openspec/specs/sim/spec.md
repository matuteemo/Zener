# sim Specification

## Purpose

Runs SPICE simulations in isolated worker processes, either as batch analyses or as live interactive runs whose inputs change while they stream samples to a supervising client.

## Requirements

### Requirement: Process isolation
Each simulation SHALL run in its own `zener-spice-worker` process. The client and any process that hosts it MUST NOT load `libngspice`.

#### Scenario: Worker crash does not reach the client
- **WHEN** the worker of a live run is killed
- **THEN** the client process keeps running and reports the simulation as failed

### Requirement: Initialization isolation
The worker SHALL NOT execute ngspice user initialization files, wherever they are found.

#### Scenario: Initialization file in the working directory
- **WHEN** the worker is launched from a directory whose `.spiceinit` contains `quit 3`
- **THEN** the simulation completes with exit code 0

#### Scenario: Initialization file in the user's home directory
- **WHEN** the home directory recorded in the password database has a `.spiceinit` that contains `quit 3`
- **THEN** the simulation completes with exit code 0

### Requirement: No residue from a killed worker
A worker that has started simulating SHALL NOT leave files, directories, shared-memory entries or client descriptors behind, even when it is killed with `SIGKILL`.

#### Scenario: Temporary directory
- **WHEN** a live worker has streamed its first sample
- **THEN** its temporary directory no longer exists on disk

#### Scenario: Shared memory and descriptors
- **WHEN** a live worker is killed and its client is destroyed
- **THEN** no Zener entry remains in `/dev/shm` and the client process has as many open descriptors as before the run

### Requirement: Batch analysis
The worker SHALL run a netlist file that contains exactly one `.op` or `.tran` analysis and write every resulting vector to a CSV file, with exit code 0.

#### Scenario: Operating point
- **WHEN** a netlist with one `.op` analysis is simulated
- **THEN** the CSV has a `time` column first and exactly one row, whose time is 0

#### Scenario: Transient
- **WHEN** a netlist with one `.tran` analysis is simulated
- **THEN** the CSV has a single `time` column, in first position, and its last row is at the stop time

#### Scenario: Subcircuit nodes
- **WHEN** the netlist instantiates a subcircuit
- **THEN** the nodes inside it appear as columns

### Requirement: Batch failure reporting
A batch run that cannot produce a trustworthy result SHALL exit with a non-zero code, print a diagnostic to standard error and write no CSV file.

#### Scenario: Invalid circuit
- **WHEN** ngspice reports an error, drops an element or cannot solve the circuit
- **THEN** the worker fails and forwards the ngspice diagnostic

#### Scenario: Unsupported analyses
- **WHEN** the netlist has no analysis, more than one, or one other than `.op` and `.tran`
- **THEN** the worker fails

#### Scenario: Benign warning
- **WHEN** ngspice prints a warning that does not affect the result
- **THEN** the warning is forwarded and the run succeeds

### Requirement: Batch inputs are never overwritten
The worker SHALL refuse to run when the output path names the netlist or the input schedule.

#### Scenario: Output equal to an input file
- **WHEN** `--output` names the netlist or the schedule file
- **THEN** the worker fails and that file is unchanged

### Requirement: Batch input schedule
A batch run SHALL accept a JSON schedule of changes to external sources, each with a source name, a simulated time and a value. An invalid schedule MUST be rejected with exit code 1 and no CSV file.

#### Scenario: Scheduled changes
- **WHEN** a schedule changes external sources during a transient
- **THEN** the circuit follows the changes within the same analysis

#### Scenario: Invalid schedule
- **WHEN** the schedule is unreadable, malformed, has a negative time or a non-finite value, repeats a source less than 20 us apart, or names a source that is not external
- **THEN** the worker exits with code 1 and reports an invalid input schedule

### Requirement: Transient accuracy
Transient results SHALL match the analytical values of the analog reference circuits within 1 %.

#### Scenario: RC step charge
- **WHEN** the RC step reference circuit is simulated
- **THEN** the capacitor voltage at one, two and five time constants is within 1 % of the exponential charge

#### Scenario: Half-wave rectifier
- **WHEN** the diode and LED rectifier reference circuit is simulated
- **THEN** the load voltage at the positive peak is within 1 % and the current at the negative peak is at most 1 uA

#### Scenario: Inverting op-amp stage
- **WHEN** the op-amp reference circuit amplifies a 0.1 V sine by 10
- **THEN** the output is inverted and its amplitude is within 1 % of 1 V

### Requirement: External inputs without halting
Sources declared `external` in the netlist SHALL change value during a transient without halting or restarting the analysis. Every change after time 0 MUST be a linear ramp of 10 us that starts from the current value.

#### Scenario: Rapid switching
- **WHEN** a switch toggles every 1 ms and a potentiometer sweeps during one transient
- **THEN** the run reaches its stop time with no convergence abort

#### Scenario: Settled values
- **WHEN** the switched LED circuit holds the wiper at a fixed position
- **THEN** the LED current and the wiper voltage are within 1 % of their expected values

#### Scenario: Ramp shape
- **WHEN** a source changes during the ramp of an earlier change
- **THEN** the new ramp starts from the value reached at that moment

### Requirement: Live run
A live run SHALL receive its netlist from the client, announce the name of every streamed channel before its first sample, and stream each accepted time point while the analysis runs.

#### Scenario: Samples arrive during the run
- **WHEN** the client starts a live transient
- **THEN** it receives samples of a named channel while the run is in the running state

#### Scenario: Invalid live netlist
- **WHEN** the netlist cannot be simulated
- **THEN** the run ends in the error state with a non-empty reason

### Requirement: Live input change
The client SHALL be able to change an external source of a live run by name, ignoring letter case.

#### Scenario: Known source
- **WHEN** the client sets an external source to a new value
- **THEN** the streamed waveform settles at the value that corresponds to it

#### Scenario: Unknown source
- **WHEN** the client sets a source that the netlist does not declare external
- **THEN** an error that names the source is reported and the run continues

### Requirement: Resolved input transitions
After a live input change, the timestep SHALL be at most 2 us until the ramp ends, in both execution modes.

#### Scenario: Points inside the ramp
- **WHEN** an input of a resistive divider changes from 0 to 5 V during a live run whose maximum step is longer than the ramp
- **THEN** the stream contains samples strictly between the initial and the final value

#### Scenario: RC response to an abrupt change
- **WHEN** the input of an RC circuit with a 100 us time constant jumps by 5 V in either mode
- **THEN** every sample is within 2 % of the jump from the analytical response to the 10 us ramp

### Requirement: Pause, resume and stop
A live run SHALL stop emitting samples while paused, continue from the same simulated time when resumed, and end with exit code 0 when stopped, whether it is running, paused or finished.

#### Scenario: Pause and resume
- **WHEN** the client pauses a run and later resumes it
- **THEN** no sample arrives while it is paused and samples arrive again afterwards

#### Scenario: Prompt reaction while waiting
- **WHEN** a pause or a stop arrives while the worker waits for the wall clock
- **THEN** it takes effect in less than 50 ms

#### Scenario: End of the analysis
- **WHEN** a transient reaches its stop time
- **THEN** the run becomes idle and the worker stays alive until it is stopped

### Requirement: Wall-clock pacing
The worker SHALL keep simulated time from running more than 1 ms ahead of wall-clock time, without busy waiting. A lag of up to 50 ms MUST be recovered; a longer lag MUST NOT be recovered by running faster than real time.

#### Scenario: Light load
- **WHEN** a circuit simulates faster than real time
- **THEN** simulated time advances at 100 % of wall-clock time, within 5 percentage points

#### Scenario: Long stall
- **WHEN** the simulation falls more than 50 ms behind
- **THEN** pacing continues from the current point

### Requirement: Speed reporting
A live run SHALL report its speed as a percentage of real time, measured over a window of at least 250 ms. The speed MUST be 0 while paused, after an exit or an error, and until the first window after a start or a resume completes.

#### Scenario: Slow motion
- **WHEN** a circuit is too heavy to run in real time in *Accurate* mode
- **THEN** the reported speed is below 100 % and within 5 percentage points of the measured one

#### Scenario: Warm-up
- **WHEN** a run has just started or resumed
- **THEN** its state is running and its speed is 0

### Requirement: Execution modes
A live run SHALL execute in *Accurate* or *Real-time* mode, chosen at start, with *Accurate* as the default. *Accurate* mode MUST keep the tolerances and maximum step of the netlist, except for the limit after an input change.

#### Scenario: Default mode
- **WHEN** the client starts a run without choosing a mode
- **THEN** the run uses *Accurate* mode

#### Scenario: Unknown mode
- **WHEN** the start request names a mode that does not exist
- **THEN** the request is rejected

### Requirement: Real-time mode
*Real-time* mode SHALL adapt its timestep limit to the load between 20 us and 100 us, except while the limit after an input change applies. It MUST NOT raise a step above the maximum step of the netlist. It SHALL relax the relative tolerance to 1e-2 unless the netlist sets its own.

#### Scenario: Heavy load
- **WHEN** the 200-section reference ladder runs in both modes with a maximum step of 100 us in the *Real-time* netlist and 20 us in the *Accurate* one
- **THEN** the *Real-time* run is faster, has no convergence abort, and its amplitudes at the op-amp output and at the internal node 30 sections into the ladder are within 5 % of those of the *Accurate* run

#### Scenario: Light load
- **WHEN** a circuit keeps within 1 ms of the clock at a 20 us step
- **THEN** the timestep limit stays at 20 us

#### Scenario: Fluctuating load after saturation
- **WHEN** a saturated run alternates steps slightly cheaper and slightly dearer than 100 us
- **THEN** the timestep limit stays at 100 us until the run is at least 1 ms ahead of the clock

#### Scenario: Resume after saturation
- **WHEN** a saturated run is paused and resumed
- **THEN** the timestep limit starts again at 20 us

### Requirement: Real-time mode is best effort
When a circuit cannot reach real time at the longest allowed step, *Real-time* mode SHALL continue in slow motion and report the actual speed. It MUST NOT exceed the step limit, skip simulated time or fail.

#### Scenario: Saturated run
- **WHEN** a circuit is too heavy for *Real-time* mode
- **THEN** the run continues, no step exceeds 100 us and the reported speed is below 100 %

### Requirement: Bounded live memory
The memory of a live worker SHALL NOT grow with the simulated time, whatever `.save` directives the netlist contains. Batch runs MUST keep every vector.

#### Scenario: Continuous run
- **WHEN** a live run streams for 60 s of simulated time
- **THEN** its resident memory at the end is within 10 % of its value at 10 s

#### Scenario: Netlist that saves signals
- **WHEN** the live netlist contains `.save` directives
- **THEN** the memory of the worker stays bounded

### Requirement: Channel selection
The client SHALL be able to name the channels that a live run streams. Without a selection, every channel MUST be streamed.

#### Scenario: Selected channels
- **WHEN** the client selects two channels of a large circuit
- **THEN** only those two are announced and streamed

#### Scenario: Unknown channel
- **WHEN** the selection contains a name that the circuit does not have, besides valid ones
- **THEN** an error that names it is reported and the valid channels are streamed

#### Scenario: Repeated channel
- **WHEN** the selection contains the same name twice, even in different letter case
- **THEN** that channel is announced and streamed once

#### Scenario: No valid channel
- **WHEN** none of the selected names exists in the circuit
- **THEN** the run ends in the error state

### Requirement: Sample transport
Samples SHALL travel in order through a shared-memory ring that never blocks the worker. When the ring is full, the new sample MUST be dropped and counted.

#### Scenario: Concurrent use
- **WHEN** the worker writes while the client reads
- **THEN** every sample arrives complete and in order

#### Scenario: Slow reader
- **WHEN** the client does not read and the ring fills up
- **THEN** the simulation continues and the number of dropped samples increases

### Requirement: Shared-memory safety
The client SHALL create the shared memory with a size that no process can change. An incompatible region MUST be rejected, and samples with non-finite numbers MUST NOT reach the consumer.

#### Scenario: Resize attempt
- **WHEN** a process tries to resize the shared memory
- **THEN** the operation fails

#### Scenario: Incompatible region
- **WHEN** a region has another protocol version, an unknown identity or a size smaller than its capacity
- **THEN** attaching to it fails

#### Scenario: Invalid sample
- **WHEN** the ring contains a sample with a non-finite time or value
- **THEN** the client discards it and delivers the valid ones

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

### Requirement: Message framing
Each control message SHALL be preceded by its length and be at most 16 MiB. A truncated or oversized message MUST be reported as an error and never delivered.

#### Scenario: Oversized message
- **WHEN** a length above 16 MiB is announced
- **THEN** the receiver reports an error

#### Scenario: Peer that closes
- **WHEN** the peer sends a complete message and closes the socket
- **THEN** the message is delivered and the next read reports an error

### Requirement: Worker supervision
The client SHALL detect every end of its worker. An end other than a requested stop MUST put the run in the error state with a non-empty reason, and later commands MUST have no effect.

#### Scenario: Killed worker
- **WHEN** the worker is killed during a run
- **THEN** the run is in the error state with a reason, and pause, resume and input changes are harmless

#### Scenario: Failed start-up
- **WHEN** the worker cannot create its temporary directory, or ngspice reports a fatal error or requests an exit while it starts
- **THEN** the run is in the error state with that cause, even after an immediate stop, and no temporary directory remains

#### Scenario: Failed start-up of a batch run
- **WHEN** ngspice requests an exit while it starts a batch run
- **THEN** the worker exits with code 1, reports the cause and writes no result

#### Scenario: Missing executable
- **WHEN** the worker executable does not exist
- **THEN** creating the client fails

### Requirement: No orphan processes
A worker SHALL NOT outlive its client.

#### Scenario: Destroyed client
- **WHEN** the client object is destroyed during a run
- **THEN** its worker process no longer exists

#### Scenario: Client process gone
- **WHEN** the control socket closes without a stop
- **THEN** the worker exits with code 1

### Requirement: Client readings
The state and the speed that the client reports SHALL be those read by its last poll, so both belong to the same moment. The dropped-sample count MUST be read directly from the ring and be available without polling.

#### Scenario: Dropped count without polling
- **WHEN** samples are dropped and the client has not polled
- **THEN** the dropped-sample count is already greater than 0

#### Scenario: Speed after a failure
- **WHEN** the client polls after its worker died
- **THEN** the state is error and the speed is 0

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
