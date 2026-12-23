---
category: sim
date: 2026-12-21
author: claude
summary: Measured results of the ngspice worker spike and the choices they support for the sim spec
status: approved
---

# ngspice Worker Spike Results

The spike required by `docs/Proposal.md` §3 (`zener-sim`) is complete. An isolated worker can run interactive circuits accurately, change their inputs without halting, and keep pace with the clock. Heavy circuits need a separate *Real-time* mode, and four gaps must be closed before the spec is frozen.

| Question | Answer |
| :--- | :--- |
| Do abrupt input changes converge? | Yes, in every case tried. No limit was found |
| Is the response to those changes accurate? | Only if the step is reduced during the change, which the worker does not do yet |
| Is `sim_ipc` fast enough? | Yes. Large circuits need channel selection to protect the ring |
| Does pacing hold real time? | Yes on light circuits. Heavy ones run in slow motion and report it |
| Is memory bounded on long runs? | Only with `.save none`: 12 MB instead of 153 MB after 60 s |
| Which *Real-time* mechanism? | An adaptive step limit of 20 to 100 us through `GetSyncData`, with `reltol=1e-2` |

The resulting requirements and decisions are in `openspec/specs/sim/spec.md` and `openspec/changes/archive/2026-12-23-define-sim-module-spec/design.md`.

## How the numbers were obtained

All runs used one machine (Intel i5-12450H, Linux) and ngspice 45.2 from the overlay port. Each figure has one of two origins:

* **Suite:** an automated test in `modules/sim/tests/` produces or checks it, so it can be repeated.
* **Prototype:** a throwaway program outside the repository measured it. The test suite cannot repeat it.

## Numerical accuracy

The reference circuits match their expected values within the 1 % tolerance of their tests. *Origin: suite.*

| Circuit | Checked | Suite |
| :--- | :--- | :--- |
| Voltage divider | Node voltages and source current | `WorkerDcDividerTests` |
| RC step charge | Capacitor voltage at 1, 2 and 5 ms | `TransientReferenceCircuitTests` |
| Half-wave LED rectifier | Load voltage at the peak, blocking current | `TransientReferenceCircuitTests` |
| Switched LED with potentiometer | LED current and wiper voltage in three positions | `InteractiveExternalSourceTests` |
| Inverting op-amp stage | Gain of -10 | `WallClockPacingTests` |

## Interactive inputs

### Convergence

ngspice external sources change inputs during a transient without `bg_halt`. Each change is a 10 us ramp.

* **Suite:** 20 switch toggles, one per millisecond, combined with potentiometer sweeps, run to the end without a convergence abort.
* **Prototype:** the same circuit ran for 1 s of simulated time with both inputs jumping every 1000, 200, 50 and 20 us. No run aborted, with 10 us steps or with 100 us steps and `reltol=1e-2`. With 100 us steps, changes requested more often than that are applied at the next time point.

### Accuracy during a change

Convergence does not guarantee a correct response. An external source sets no breakpoint, so ngspice does not know that a ramp has started and can cross it in one step.

Largest error of an RC circuit with a 100 us time constant and 5 V jumps, against the analytical response. *Origin: prototype.*

| Maximum step | `reltol` | Error today | Error with a 2 us limit during the ramp |
| :--- | :--- | :--- | :--- |
| 10 us | default | 0.004 V | not measured |
| 20 us | default | 0.24 V | 0.005 V |
| 100 us | `1e-2` | 1.40 V | 0.06 V |

This also affects *Accurate* mode, which uses 20 us steps. The limit adds about 8 time points per change. The proposal applies it in both modes (`TASK-013`).

## `sim_ipc` throughput and latency

*Origin: prototype.* The suite checks order, integrity and drop counting, but not speed.

| Measurement | Result |
| :--- | :--- |
| Ring throughput between two processes, 50 million samples | 23.4 M samples/s, all in order |
| Ring latency with a reader that never sleeps | 0.15 us median, 1.2 us p99, 0.8 ms maximum |
| From `set_input` to the first settled sample, 500 changes | 0.40 ms median, 0.75 ms p99, 0.79 ms maximum |

A reader at 60 Hz adds up to one frame (16.7 ms) to these latencies.

### Ring capacity

The default ring holds 65 536 samples. At real time with 20 us steps, a circuit produces 50 000 samples per second and channel, so a reader at 60 Hz has room for about 78 channels.

| Circuit, read at 60 Hz | Channels | Speed | Samples dropped |
| :--- | :--- | :--- | :--- |
| Op-amp stage | 5 | 100 % | none |
| 200-section ladder, two saved signals | 2 | 41 % | none |
| 200-section ladder, `.save none` | 205 | 32-34 % | 0 to 0.1 % |

Streaming every signal slows the ladder and already reaches the limit of the ring at a third of real time. The proposal lets the client choose the channels (`TASK-012`).

## Wall-clock pacing

*Origin: suite (`WallClockTimingTests`, `WallClockPacerTests`, `WallClockSessionTests`).*

* The op-amp stage runs at 100 % of real time, within the 5 points that its test allows.
* The 200-section ladder ran at 38 to 43 % in *Accurate* mode across runs. The reported speed matches the measured one within 5 points.
* Pause and stop take effect in less than 50 ms while the worker waits for the clock.
* Lags of up to 50 ms are recovered. Longer ones are not, so the run never rushes to catch up.
* The speed is measured over at least 250 ms, so it reads 0 for that long after a start or a resume.

## Continuous runs and memory

By default ngspice keeps every time point. Resident memory of the worker on the op-amp stage. *Origin: suite (`WallClockMeasurementTests`), which records the values without asserting them.*

| Simulated time | 10 s | 20 s | 30 s | 40 s | 50 s | 60 s |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| Full history | 35 MB | 59 MB | 82 MB | 106 MB | 129 MB | 153 MB |
| `.save none` | 12 MB | 12 MB | 12 MB | 12 MB | 12 MB | 12 MB |

**Strategy:** a continuous run is a `.tran` with a very long stop time and `.save none`, which still streams every signal. The worker will add the directive itself in live mode, so that no caller can forget it. Batch runs keep the full history, because their CSV needs it.

## *Real-time* mode

A mechanism qualified with at least 95 % of real time and at most 5 % of amplitude error on the heavy load.

| Mechanism | 200 sections | 300 sections | Amplitude error | Origin |
| :--- | :--- | :--- | :--- | :--- |
| None (*Accurate*, 20 us) | 38-43 % | 26 % | 0.001 % | suite; 300: prototype |
| `reltol=1e-2` | 40-43 % | not measured | 0.01 % | suite |
| Fixed 60 us step | 93-99 % | not measured | 0.03 % | suite |
| Fixed 100 us step | 98-99 % | not measured | 0.69 % | suite |
| Fixed 100 us step, `reltol=1e-2` | 99-100 % | not measured | 0.01 % | suite |
| Adaptive limit, 20-100 us | 97-100 % | 66-68 % | at most 0.9 % | prototype |
| **Adaptive limit with `reltol=1e-2`** | **100 %** | **91 %** | **at most 0.9 %** | prototype |
| Forced step, 20-100 us | 100 % | 92 % | at most 0.9 % | prototype |

**Choice: the adaptive limit with `reltol=1e-2`.**

* Its longest step stays accurate inside the ladder, not only at the op-amp output (see below).
* It uses long steps only while the circuit lags, so light circuits keep their accuracy. A fixed 100 us step penalizes every circuit.
* It respects the error control of ngspice. Forcing the step gains one point and overrides it.
* The fixed 60 us step fell below 95 % in one of two runs.

### Accuracy inside the ladder

The errors above are measured at the op-amp output, which an ideal source drives, so they say little about the rest of the circuit. This table shows the amplitude at internal nodes, against the 20 us run. It uses a fixed 100 us step with `reltol=1e-2`, the longest step that the adaptive limit allows. *Origin: prototype.*

| Node | Sections from the output | Amplitude at 20 us | Error at 60 us | Error at 100 us |
| :--- | :--- | :--- | :--- | :--- |
| `t1` | 10 | 510 mV | 0.3 % | 0.8 % |
| `t2` | 20 | 291 mV | 0.6 % | 1.7 % |
| `t3` | 30 | 166 mV | 0.9 % | 2.6 % |
| `t5` | 50 | 54 mV | 1.5 % | 4.4 % |

The 20 us run is a valid reference: it differs from a 5 us run by at most 0.15 % at these nodes. The spec checks `t3` as well as the output.

### Saturated circuits

**The mode is best effort.** No mechanism reached 95 % on 300 sections. A saturated circuit continues in slow motion and reports its real speed.

## Defects found

| Defect | Effect | Fix |
| :--- | :--- | :--- |
| The worker runs the `.spiceinit` of the user's home directory | A user file can change or break any simulation. One that contained `quit 3` crashed the worker | `TASK-011` |
| A worker killed with `SIGKILL` leaves an empty `/tmp/zener-spice-worker-*` directory | 31 of them had accumulated on the development machine | `TASK-011` |

* **Cause of the first:** ngspice finds the home directory in the password database, not in `HOME`, so the isolation chosen in `TASK-003` does not cover it.
* **Fix of both, checked with a prototype:** place a `.spiceinit` with a single comment line in the temporary directory, and delete that directory as soon as ngspice has started. Only a kill during start-up can then leave it behind. The file must not be empty, because ngspice then leaks 2 bytes and the run fails under `asan`.

## Limits of these results

* One machine was used. Speeds will differ on others, so the spec compares modes instead of fixing percentages where it can.
* *Real-time* mode was measured with a steady 1 kHz sine. It has not been combined with input changes under a heavy load; `TASK-014` must do it.
* The error inside the ladder was measured with fixed steps. The adaptive limit was only measured at the op-amp output.
* Only analog circuits with a few component types were simulated. Transistor and switching power circuits were not.
* `HeavyLoadReportsItsSlowMotion` expects less than 90 %. A machine more than twice as fast will need a heavier ladder.
