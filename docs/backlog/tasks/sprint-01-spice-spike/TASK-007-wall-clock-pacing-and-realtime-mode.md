---
id: TASK-007
title: "Validate wall-clock pacing (% real time) and Real-time mode on an op-amp circuit"
phase: mvp
sprint: sprint-01-spice-spike
module: sim
owner: claude
auditor: antigravity
status: done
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
* `modules/sim/src/worker/LiveSession.hpp`
* `modules/sim/src/worker/LiveSession.cpp`
* `modules/sim/src/worker/SpiceWorkerEngine.cpp`
* `modules/sim/CMakeLists.txt`
* `modules/sim/tests/LiveRun.hpp`
* `modules/sim/tests/WallClockPacerTests.cpp`
* `modules/sim/tests/WallClockSessionTests.cpp`
* `modules/sim/tests/WallClockPacingTests.cpp`
* `modules/sim/tests/WallClockTimingTests.cpp`
* `modules/sim/tests/WallClockMeasurementTests.cpp`

## Test First
Write accuracy and pacing tests before implementing `WallClockPacer` (`AGENTS.md` §4):
* Test executables (`gtest`), one per label set because `zener_add_gtest` labels whole executables:
  * `WallClockPacerTests` (no label, no `ngspice`, runs under `tsan`): `WallClockPacerTests.cpp` and `WallClockSessionTests.cpp`.
  * `WallClockPacingTests` (`ngspice`): accuracy, `droppedCount()` and *Real-time* candidates.
  * `WallClockTimingTests` (`ngspice`, `timing`): speed under both loads and wake-up limits.
  * `WallClockMeasurementTests` (`ngspice`, `measurement`): continuous-run memory, run on demand.
* Assertions:
  1. `inverting_opamp_stage.cir` (own VCVS macromodel, open-loop gain $10^5$, $R_{\text{in}} = 1\,\text{k}\Omega$, $R_f = 10\,\text{k}\Omega$, `SIN(0 0.1 1k)`): output amplitude $1.0\,\text{V}$ within $1\%$, inverted.
  2. Both loads use max step $20\,\mu\text{s}$ and run for $2\,\text{s}$ of wall time, then `stop`. Light load (op-amp stage): simulated/wall time is $1.00 \pm 0.05$. Heavy load (ladder): reported speed is below $90\%$. In both, the reported value is within 5 percentage points of the measured ratio. Label `timing`.
  3. `pause` or `stop` interrupts pacing in `< 50 ms` (label `timing`); under `asan` and `tsan` the same paths run without the time limit in `WallClockSessionTests`, which drives `LiveSession` without `ngspice`, because the `tsan` preset excludes the `ngspice` label.
  4. Each netlist-only *Real-time* candidate (coarser maximum timestep, relaxed `reltol`) completes without convergence aborts; speed and amplitude error are recorded, not asserted. `GetSyncData` step control has no automated test here: it is measured with a throwaway prototype outside the repository, and its numbers go to `TASK-008`.
* Verification command: `cmake --build --preset headless && ctest --preset headless -R WallClock --output-on-failure`; memory on demand: `ctest --test-dir build/headless -L measurement --verbose`

## Acceptance Criteria
* [x] Op-amp reference circuit validates closed-loop gain within $\le 1\%$ in *Accurate* mode
* [x] `% real time` metric is accurate under both light and heavy load, and `pause`/`stop` wake promptly
* [x] *Real-time* candidates and continuous-run memory are measured for `TASK-008`

## Audit Checklist
* [x] Pacing occurs inside `zener-spice-worker`, not in the client (`docs/Proposal.md` §3)
* [x] No busy-wait spinloop burning CPU while paused or waiting on pacing
* [x] Passes cleanly under `headless` and `asan` presets
* [x] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-05 | todo | @antigravity — Drafted for Sprint 01 (pending @developer approval)
* 2026-12-05 | todo | @claude — Revised after developer-approved audit: pacing numbers, Real-time candidates and continuous run
* 2026-12-21 | todo | @claude — Scope gains the `SimClient` getters `percentRealTime()` and `droppedCount()`, from the `TASK-006` audit (`docs/sync/012`), approved by @developer
* 2026-12-21 | todo | @claude — Assertion 4 covers only the netlist-only candidates; `GetSyncData` is measured outside the repository, so the `start` message gains no mode field before `TASK-008` chooses a mechanism, approved by @developer
* 2026-12-21 | in-progress | @claude — Red tests started on @developer order; pacer tests without `ngspice` for `tsan`, one executable per label set and the missing Target Files added, approved by @developer
* 2026-12-21 | audit | @claude — Pacing and `SimClient` getters implemented after @developer approved the tests; `headless` and `asan` pass 189 non-`timing` tests each, `tsan` 124, and `WallClockTimingTests` passes 5 consecutive runs. Measurements for `TASK-008`:
  * Heavy load: 200 RC-diode sections, 42 % real time in *Accurate* mode. The speeds below are capped at 100 % by pacing.
  * Netlist-only candidates on 200 sections (speed, output amplitude error): `reltol=1e-2` 43 %, 0.01 %; 60 us step 99 %, 0.03 %; 100 us step 99 %, 0.69 %; 100 us step with `reltol=1e-2` 99 %, 0.01 %. Before pacing they reached 43 %, 103 %, 108 % and 153 %.
  * `GetSyncData` (prototype outside the repository, 20-100 us, 200 and 300 sections; accurate mode gives 26 % on 300): capping the step 97-100 % and 66-68 %; capping with `reltol=1e-2` 100 % and 91 %; forcing the step 100 % and 92 %. Maximum amplitude error 0.9 %, no convergence aborts. It adapts the step to the load, and no mechanism reached 95 % on 300 sections.
  * Continuous run of the op-amp stage, resident memory from 10 s to 60 s: 35, 59, 82, 106, 129 and 153 MB with full history; constant 12 MB with `.save none`, which still streams every signal. Proposed strategy: `.save none`.
* 2026-12-21 | done | @claude — Audit passed by @antigravity with no changes requested (`docs/sync/013`), PR #18 approved by @developer; follow-ups carried to `TASK-008`
