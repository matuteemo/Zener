---
id: TASK-007
title: "Validate wall-clock pacing (% real time) and Real-time mode on an op-amp circuit"
phase: mvp
sprint: sprint-01-spice-spike
module: sim
owner: claude
auditor: antigravity
status: todo
updated: 2026-12-21
signed_by: "@claude"
depends_on: ["TASK-006"]
openspec: null
created: 2026-12-05
---

# TASK-007 — Validate wall-clock pacing (% real time) and Real-time mode on an op-amp circuit

## Goal
Implement worker-side wall-clock pacing inside `libngspice`'s data callback for *Accurate* mode (reporting live `% real time` speed) and evaluate candidate mechanisms for *Real-time* mode on an inverting op-amp reference circuit. Also determine how a continuous interactive transient is kept running and how its memory behaves.

## Scope
* **In scope:**
  * Wall-clock throttling inside `zener-spice-worker`'s `SendData` callback with interruptible sleep so `pause`/`stop` wake immediately.
  * Live `% real time` speed ratio calculation emitted in `sim_ipc` status snapshots.
  * `SimClient` getters `percentRealTime()` and `droppedCount()`, so its consumer reads the live speed and the samples lost to a full ring.
  * Reference circuit `tests/reference_circuits/inverting_opamp_stage.cir` ($G = -R_f / R_{\text{in}}$) plus `tests/reference_circuits/heavy_load_ladder.cir`: the same stage followed by an RC-diode ladder, long enough that *Accurate* mode reports below $50\%$ on the development machine (record the length). Its load comes from the circuit, not from an artificial step cap.
  * Candidate *Real-time* mechanisms to measure: coarser maximum timestep, relaxed tolerances (`reltol`), and `GetSyncData` step control. A mechanism qualifies with $\ge 95\%$ real time and output amplitude error $\le 5\%$ on the heavy configuration; if none qualifies, report it.
  * Continuous run (label `measurement`): a `.tran` with a very long stop time, run for $60\,\text{s}$ of simulated time; record resident memory every $10\,\text{s}$ and propose the strategy that bounds it.
* **Out of scope:**
  * `zener-ui` speed indicator widget, automatic schematic model swapping.

## Target Files
* `tests/reference_circuits/inverting_opamp_stage.cir`
* `tests/reference_circuits/heavy_load_ladder.cir`
* `modules/sim/include/zener/sim/SimClient.hpp`
* `modules/sim/src/client/SimClient.cpp`
* `modules/sim/src/worker/WallClockPacer.hpp`
* `modules/sim/src/worker/SpiceWorkerEngine.cpp`
* `modules/sim/tests/WallClockPacingTests.cpp`

## Test First
Write accuracy and pacing tests before implementing `WallClockPacer` (`AGENTS.md` §4):
* Test file: `modules/sim/tests/WallClockPacingTests.cpp` (`gtest`).
* Assertions:
  1. `inverting_opamp_stage.cir` (own VCVS macromodel, open-loop gain $10^5$, $R_{\text{in}} = 1\,\text{k}\Omega$, $R_f = 10\,\text{k}\Omega$, `SIN(0 0.1 1k)`): output amplitude $1.0\,\text{V}$ within $1\%$, inverted.
  2. Both loads use max step $20\,\mu\text{s}$ and run for $2\,\text{s}$ of wall time, then `stop`. Light load (op-amp stage): simulated/wall time is $1.00 \pm 0.05$. Heavy load (ladder): reported speed is below $90\%$. In both, the reported value is within 5 percentage points of the measured ratio. Label `timing`.
  3. `pause` or `stop` interrupts pacing in `< 50 ms` (label `timing`); under `asan` and `tsan` the same paths run without the time limit.
  4. Each *Real-time* candidate completes without convergence aborts; speed and amplitude error are recorded, not asserted.
* Verification command: `cmake --build --preset headless && ctest --preset headless -R WallClockPacingTests --output-on-failure`

## Acceptance Criteria
* [ ] Op-amp reference circuit validates closed-loop gain within $\le 1\%$ in *Accurate* mode
* [ ] `% real time` metric is accurate under both light and heavy load, and `pause`/`stop` wake promptly
* [ ] *Real-time* candidates and continuous-run memory are measured for `TASK-008`

## Audit Checklist
* [ ] Pacing occurs inside `zener-spice-worker`, not in the client (`docs/Proposal.md` §3)
* [ ] No busy-wait spinloop burning CPU while paused or waiting on pacing
* [ ] Passes cleanly under `headless` and `asan` presets
* [ ] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-05 | todo | @antigravity — Drafted for Sprint 01 (pending @developer approval)
* 2026-12-05 | todo | @claude — Revised after developer-approved audit: pacing numbers, Real-time candidates and continuous run
* 2026-12-21 | todo | @claude — Scope gains the `SimClient` getters `percentRealTime()` and `droppedCount()`, from the `TASK-006` audit (`docs/sync/012`), approved by @developer
