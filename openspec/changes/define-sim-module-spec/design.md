# Design

## Context

See `proposal.md` for the motivation. The code of `modules/sim/` is the production base and its structure stays: `sim` (client), `sim_ipc` (protocol, ring, framing) and `sim_worker` (the only target that links `libngspice`).

How a live step works today, and where this change acts (marked with `*`):

```mermaid
flowchart TD
    A["ngspice accepts a time point"] --> B["SendData: push samples<br/>* only selected channels"]
    B --> C["Pace to the wall clock,<br/>wait while paused"]
    C --> D["Apply pending set_input<br/>as a 10 us ramp"]
    D --> E["* GetSyncData: limit the next step"]
    E --> F["ngspice solves the next point,<br/>reading external sources"]
    F --> A
```

`GetSyncData` is not registered yet. In ngspice 45.2 (`dctran.c`, `sharedsync` with `loc = 0`) it runs after `SendData` on the same thread and can change the step that is about to be taken.

### Measurements behind the decisions

The full report is `docs/sim/2026-12-21_sim_ngspice-spike-results.md`. These figures were taken on the development machine (i5-12450H). Rows marked *prototype* come from throwaway programs outside the repository, so the test suite cannot reproduce them.

| Measurement | Result | Origin |
| :--- | :--- | :--- |
| Error of an RC (100 us), 5 V jumps, 20 us step | 0.24 V; 0.005 V with a 2 us limit in the ramp | prototype |
| Same, 100 us step and `reltol=1e-2` | 1.40 V; 0.06 V with the limit | prototype |
| Inputs changed every 20 us to 1 ms, switched potentiometer | no convergence abort | prototype |
| Adaptive 20-100 us limit with `reltol=1e-2` | 100 % on 200 sections, 91 % on 300 | prototype (`TASK-007`) |
| *Accurate* mode, 200 and 300 sections | 38-43 % and 26 % | `WallClockCandidateTests`; prototype |
| Fixed 60 us step, 200 sections | 93-99 % in two runs | `WallClockCandidateTests` |
| Amplitude error at ladder node `t3` (30 sections in), fixed 100 us step and `reltol=1e-2` | 2.6 % against the 20 us run | prototype |
| Worker memory, 60 s | 153 MB with history, 12 MB with `.save none` | `WallClockMeasurementTests` |
| Ladder with `.save none` | 205 channels instead of 2; speed falls from 41 % to 32-34 % | prototype |
| Ring throughput between two processes | 23.4 M samples/s | prototype |
| Ring latency, busy reader | 0.15 us median, 1.2 us p99 | prototype |
| `set_input` until the settled sample arrives | 0.40 ms median, 0.75 ms p99 | prototype |

### Measurements of this change

Each task fills the last column with the same test that gave the baseline. Baseline taken on 2026-12-22 with the `headless` preset, before any correction.

| Task | Measurement | Test | Baseline | After |
| :--- | :--- | :--- | :--- | :--- |
| `TASK-011` | Home `.spiceinit` with `quit 3` | `WorkerIsolationTests` | the worker dies | exit code 0, right result |
| `TASK-011` | Directory of a live worker | `LiveWorkerIsolationTests` | still on disk | deleted; 0 directories left by 400 runs stopped during their first 10 ms |
| `TASK-012` | Resident memory at 10 s and 60 s, no `.save` lines | `WallClockMeasurementTests` | 35.5 MB, 152.7 MB | 11.8 MB, 11.8 MB |
| `TASK-012` | Same, three signals in `.save` | `WallClockMeasurementTests` | 27.7 MB, 105.8 MB | 11.8 MB, 11.8 MB |
| `TASK-013` | Longest step across a ramp, limit 2 us | `InputTransitionTests` | 100 us, no point inside | at most 2 us |
| `TASK-013` | Worst RC error, *Accurate*, limit 2 % | `InputTransitionTests` | 4.8 % | 0.1 % |
| `TASK-013` | Speed of 200 sections, still and with an input switched every 50 ms | one-off program | not measured | 39.7 %, 39.6 % |
| `TASK-014` | Worst RC error with a 100 us step, limit 2 % | `RealTimeModeTests` | 28.0 % | 0.1 % |
| `TASK-014` | Speed in *Accurate* mode, 200 and 300 sections | `RealTimeMeasurementTests` | 37 %, 27 % | 38 %, 25 % (unchanged) |
| `TASK-014` | Speed in *Real-time* mode, 200 and 300 sections | `RealTimeMeasurementTests` | no such mode | 99.4-99.6 %, 85-96 %; amplitude error 0.9 % and 2.5 % at `t3`, below 0.1 % at `out` |
| `TASK-014` | Same, with an input switched every 50 ms | `RealTimeMeasurementTests` | no such mode | 99.6 %, 87-94 %; amplitude error 1.0 % and 2.8 % at `t3` |
| `TASK-014` | Mean step with 200, 300 and 1000 sections | one-off program | no such mode | 60, 98 and 100 us; 1000 sections run at 25 % |

## Goals / Non-Goals

**Goals:**
* Every requirement traces to an existing test or to the task that writes it (see Traceability).
* The new behavior fits in the current worker and client classes, with no new process, thread or dependency.

**Non-Goals:**
* Real time for every circuit. *Real-time* mode is best effort.
* Restructuring ratified code.

## Decisions

**D1. Initialization isolation with a comment-only `.spiceinit`.** Before `ngSpice_Init`, the worker writes a `.spiceinit` with one comment line (`*`) in its temporary directory. ngspice reads the file of the working directory first, and only looks in the home directory when there is none.
* The home directory comes from `getpwuid`, so the current `setenv("HOME")` protects nothing and is removed. This corrects the `TASK-003` decision, which was based on a test with `$HOME`.
* The file must not be empty: on a file of 0 bytes ngspice leaks 2 bytes, and every worker run fails under `asan`. With the comment line the same probe exits cleanly.
* Alternative rejected: `ngSpice_nospiceinit()`. It crashed before `ngSpice_Init` in `TASK-003`, and this Linux build ignores its flag.
* Test: a small preloaded library makes `getpwuid` return a test directory, so the real home is never touched. The library is built without sanitizers, and under `asan` that worker process alone needs `verify_asan_link_order=0`.

**D2. The temporary directory is removed right after `ngSpice_Init`.** ngspice does not need it later: a prototype ran a full transient after the removal. The worker stays in the deleted directory, so relative `.include` paths keep failing as they do today. A kill during start-up, before the removal, can still leave the directory. ngspice starts before the worker listens for commands, so a `stop` cannot fall in that window.
* Test: `/proc/<pid>/cwd` of the worker points to a deleted directory. Listing `/tmp` would race with other tests.
* Alternative rejected: cleanup by `SimClient` when it reaps the worker. It needs the path to travel between processes and does nothing if the client dies too.

**D3. The worker enforces `.save none` in live mode.** It inserts the directive after the title line of the netlist. With it, ngspice ignores the signals listed in other `.save` lines and streams every vector. The flags `.save nosub` and `.save nointernals` still hide the nodes they name; memory stays bounded either way. Batch mode does not insert it, because the CSV needs the full history.
* The netlist compiler already emits `.save none`. The worker repeats it, because other callers can forget it; a repeated directive has no effect.
* Alternative rejected: leaving it to the netlist compiler. A caller could forget it, and memory would grow without a visible failure.

**D4. Channel selection in `start`.** `channels` is a list of vector names as the channel table reports them (`out`, `vled#branch`), compared in lower case. An empty list means every channel. Decoding rejects empty names, and repeated names are merged. The filter runs in the worker when it builds the channel table, so unselected vectors cost nothing in the ring.
* Without a selection, a client that polls at 60 Hz with a 20 us step has room for about 78 channels in the default ring of 65 536 samples.
* Alternative rejected: reading the `.save` lines of the netlist. It needs a SPICE parser in the worker and gives `.save` a second meaning.

**D5. Step limit after an input change.** The `GetSyncData` callback lowers the next step to 2 us while any input ramp is active. Input changes are applied in `SendData`, just before the callback, so the first step of the ramp is already limited. It acts only when `loc` is 0, always returns 0 and only lowers the proposed step, so it never forces a longer step or a redo.
* An external source sets no breakpoint, so ngspice does not see the ramp. That is why a step limit alone cannot solve this.
* The cost is about 8 extra points per change. It applies to *Accurate* mode too, where the error without it reached 5 % of the jump.
* The batch input schedule keeps its behavior.

**D6. *Real-time* mode.** The same callback applies an adaptive limit that starts at 20 us, grows with the lag up to 100 us and returns to 20 us when the run keeps up. The worker also inserts `.options reltol=1e-2` after the title line. The last option wins in ngspice, so an explicit `reltol` in the netlist prevails.
* The lag comes from `WallClockPacer`, which already compares both clocks. The limit is a function of the lag, so a steady load settles at a constant step: 20 us up to 1 ms of lag, then linear up to 100 us at 10 ms. When the pacer gives up a lag longer than 50 ms, the limit holds 100 us until the run is 1 ms ahead of the clock, which is when the worker really waits; otherwise it would fall to 20 us after a pacer reset or a single cheap step. A resume starts again from 20 us. The measurements of `TASK-014` confirmed the 1 ms and 10 ms constants.
* Accuracy is checked at the op-amp output and at ladder node `t3`. The output alone proves little, because an ideal source drives it. Deeper nodes carry too little signal: at `t5` the error already reaches 4.4 % of a 54 mV amplitude.
* The ramp limit of D5 takes precedence.
* Alternatives rejected: a fixed 60 us step did not hold 95 % in every run, and a fixed 100 us step loses accuracy on circuits that do not need it. Relaxing `reltol` alone barely helps. Forcing the step gives almost the same speed (92 % on 300 sections) and overrides the error control of ngspice.

**D7. Maximum step of the netlist.** ngspice never exceeds the `TMAX` of `.tran`, so the netlist sets the upper bound: 20 us in *Accurate* mode and 100 us in *Real-time* mode. The netlist compiler must emit these values; it already emits 20 us, as `openspec/specs/schematic/spec.md` requires. The 100 us value comes with the change that lets `session` choose the mode. The worker does not rewrite `.tran`, because that needs a parser and existing tests use long steps on purpose. In *Real-time* mode the worker still enforces its 100 us limit.

**D8. `sim_ipc` stays free of Zener dependencies.** `docs/Proposal.md` §4.3 makes it depend on `contracts`; it will link it when the `SimStream` IR is generated from its schema. The `ISimulator` port and its adapter `SpiceSimulator` already exist (`TASK-016`, `TASK-019`) and this change does not alter them. The control protocol is internal to the module, so it has no JSON Schema.

**D9. Protocol version 2.** `start` becomes `{type, version, netlist, channels, mode}` with every field required, and `mode` is `accurate` or `real_time`. `TASK-012` adds both fields at once, so the schema and the approved literals of `ControlProtocolTests` change only once. Between the commits of `TASK-012` and `TASK-014` the worker ends a `real_time` run with an error instead of silently running it as *Accurate*. The ring header shares the version constant. The version is checked before the other fields, so a peer of version 1 gets a protocol mismatch and not a malformed message.

## Traceability

Every suite lives in `modules/sim/tests/`.

| Requirement | Tests |
| :--- | :--- |
| Process isolation | `SimIpcIntegrationTests` (`KilledWorker*`) |
| Initialization isolation | `WorkerDcDividerTests` (`InitFileInTheWorkingDirectoryIsNotExecuted`), `WorkerIsolationTests` |
| No residue from a killed worker | `SimIpcIntegrationTests` (`KilledWorkerLeaksNoSharedMemoryOrDescriptor`), `LiveWorkerIsolationTests` |
| Batch analysis, failure reporting, no overwriting | `WorkerDcDividerTests`; schedule file: `InteractiveExternalSourceTests` (`OutputNeverOverwritesTheSchedule`) |
| Batch input schedule | `InteractiveExternalSourceTests` |
| Transient accuracy | `TransientReferenceCircuitTests`, `WallClockPacingTests` (`InvertingOpAmpAmplifiesByTheResistorRatio`) |
| External inputs without halting | `InteractiveExternalSourceTests`, `InteractiveExternalSourceRegistryTests` |
| Live run | `SimIpcIntegrationTests` (`StartStreamsLiveSamples`, `InvalidNetlistIsReportedAsAnError`) |
| Live input change | `SimIpcIntegrationTests` (`SetInputChangesTheWaveform`, `UnknownInputReportsAnErrorAndTheRunContinues`) |
| Resolved input transitions | `InputTransitionTests`, `RealTimeModeTests` (`AbruptChangesFollowTheAnalyticalResponse`) |
| Pause, resume and stop | `SimIpcIntegrationTests`, `WallClockSessionTests`, `WallClockTimingTests` (`*WakesAWaitingWorker`) |
| Wall-clock pacing | `WallClockPacerTests`, `WallClockSessionTests`, `WallClockTimingTests` (`LightLoadRunsInRealTime`) |
| Speed reporting | `WallClockPacerTests`, `WallClockSessionTests`, `WallClockTimingTests` (`HeavyLoadReportsItsSlowMotion`) |
| Execution modes | `ControlProtocolTests`, `WallClockTimingTests` (default mode), `RealTimeModeTests` |
| Real-time mode | `StepLimiterTests`, `RealTimeModeTests`, `RealTimeMeasurementTests`, `WallClockSessionTests` (`ResumeStartsAgainFromTheShortestStep`) |
| Real-time mode is best effort | `RealTimeModeTests` (`SaturatedRunContinuesInSlowMotionWithinTheStepLimit`) |
| Bounded live memory | `LiveMemoryTests`, `WallClockMeasurementTests` |
| Channel selection | `LiveChannelTests` |
| Sample transport | `ShmRingBufferTests`, `WallClockLiveTests` |
| Shared-memory safety | `ShmRingBufferTests`, `StreamSampleTests`, `SimIpcIntegrationTests` (`SharedMemoryCannotBeResized`, `InvalidSamplesNeverReachTheConsumer`) |
| Control protocol | `ControlProtocolTests`, `ControlChannelTests` |
| Protocol version | `ControlProtocolTests` |
| Message framing | `ControlChannelTests` |
| Worker supervision | `SimIpcIntegrationTests` (`KilledWorkerLeavesTheClientInError`, `CommandsToAKilledWorkerAreHarmless`, `MissingWorkerExecutableThrows`), `WorkerStartupFailureTests` |
| No orphan processes | `SimIpcIntegrationTests` (`DestroyedClientLeavesNoWorker`), `SimIpcWorkerTests` |
| Client readings | `WallClockLiveTests` (`DroppedCountReportsSamplesLostToAFullRing`), `SimIpcIntegrationTests` (`KilledWorkerReportsZeroSpeed`) |

## Risks / Trade-offs

* [The adaptive limit could oscillate around the point where the circuit keeps up] → `TASK-014` tests the limit logic without ngspice, with a simulated clock.
* [`.save none` streams all 205 vectors of the ladder in tests that relied on its `.save` line, which slows them] → `TASK-012` checks the `WallClock` suites. If they need a channel selection, the edit is already authorized and is reported with its reason.
* [A client can still overflow the ring by selecting nothing on a large circuit] → Drops are counted and visible. The caller selects channels or raises the ring capacity.
* [Speed tests depend on the machine] → They compare both modes instead of asserting a fixed percentage. `HeavyLoadReportsItsSlowMotion` expects less than 90 % and would need a heavier ladder on a machine more than twice as fast.

## Migration Plan

None outside the module: no released client exists. Client and worker are built together, and a version mismatch is reported as an error. Each task is one commit and can be reverted on its own, in reverse order.
