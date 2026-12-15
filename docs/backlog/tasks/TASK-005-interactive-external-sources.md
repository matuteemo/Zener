---
id: TASK-005
title: "Implement hot interactive inputs via ngspice external sources (GetVSRCData / GetISRCData)"
phase: mvp
sprint: sprint-01-spice-spike
module: sim
owner: claude
auditor: antigravity
status: done
updated: 2026-12-14
signed_by: "@antigravity"
depends_on: ["TASK-004", "TASK-010"]
openspec: interactive-external-sources
created: 2026-12-05
---

# TASK-005 — Implement hot interactive inputs via ngspice external sources (GetVSRCData / GetISRCData)

## Goal
Validate live interactive input changes during a running transient simulation **without** `bg_halt`/`alter`/`bg_resume` by wiring `sharedspice.h` external-source callbacks (`GetVSRCData` / `GetISRCData`) to a smooth switch and a behavioral potentiometer. Inputs are driven by a deterministic schedule in simulated time, since the control channel arrives later (`TASK-006`).

## Scope
* **In scope:**
  * Atomic input registry read inside `GetVSRCData` / `GetISRCData` callbacks on every ngspice timestep.
  * Worker CLI option `--inputs <schedule.json>`: source name, simulated time, value; each change is a linear ramp of $10\,\mu\text{s}$.
  * Reference netlist `tests/reference_circuits/switched_led_potentiometer.cir`: $5\,\text{V}$, switch, $1\,\text{k}\Omega$ potentiometer, $100\,\text{nF}$ from wiper to ground, $220\,\Omega$, LED (`DLED` of `TASK-004`).
  * Switch: B-source conductance, `tanh` transition centred at control $0.5$ with width $0.05$, $R_{\text{on}} = 1\,\Omega$, $R_{\text{off}} = 1\,\text{G}\Omega$.
  * Potentiometer: B-sources; each segment clamped to a minimum of $1\,\Omega$.
  * Stress test performing rapid repeated switch toggles and wiper sweeps during one continuous `.tran`.
* **Out of scope:**
  * Shared-memory IPC transport (`TASK-006`).
  * `bg_halt`/`alter`/`bg_resume` fallback (used only if external sources cannot model a specific case per `AGENTS.md` §3.7).

## Target Files
* `tests/reference_circuits/switched_led_potentiometer.cir`
* `modules/sim/src/worker/ExternalSourceRegistry.hpp`
* `modules/sim/src/worker/SpiceWorkerEngine.cpp`
* `modules/sim/tests/InteractiveExternalSourceTests.cpp`
* `modules/sim/tests/InteractiveExternalSourceRegistryTests.cpp`

## Test First
Write the stress and accuracy test before implementing the external-source callbacks (`AGENTS.md` §4):
* Test file: `modules/sim/tests/InteractiveExternalSourceTests.cpp` (`gtest`).
* Assertions:
  1. 20 switch toggles, one every $1\,\text{ms}$ of simulated time, in one `.tran` with max step $10\,\mu\text{s}$ produce **zero** `timestep too small` or convergence aborts.
  2. When switch control is open, LED current stays $\approx 0$ ($\le 1\,\mu\text{A}$).
  3. Closed, wiper $0.0 \rightarrow 0.5 \rightarrow 1.0$ held $5\,\text{ms}$ each, sampled at the end of each hold (27 °C): $I \le 1\,\mu\text{A}$; then $I = 1.001\,\text{mA}$, wiper node $2.247\,\text{V}$; then $I = 12.65\,\text{mA}$, wiper node $4.965\,\text{V}$; each within $1\%$.
  4. A concurrent writer/reader test of the input registry passes under `tsan`.
* Verification command: `cmake --build --preset headless && ctest --preset headless -R InteractiveExternalSource --output-on-failure`

## Acceptance Criteria
* [x] External sources update live during `.tran` without halting or restarting `ngspice`
* [x] Rapid switch toggling and potentiometer sweeping converge reliably with zero aborts
* [x] Passes cleanly under `headless` and `asan` presets with no data race reported by the `tsan` preset

## Audit Checklist
* [x] Uses `EXTERNAL` sources + `GetVSRCData`/`GetISRCData` per `docs/Proposal.md` §3 (`zener-sim`) and `AGENTS.md` §3.7
* [x] `ExternalSourceRegistry` is header-only with no ngspice include, so its unit test links no `libngspice`
* [x] Callback state handoff uses lock-free atomics (no mutex contention inside ngspice inner loop)
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-05 | todo | @antigravity — Drafted for Sprint 01 (pending @developer approval)
* 2026-12-05 | todo | @claude — Revised after developer-approved audit: input schedule, circuit values and tsan criterion
* 2026-12-11 | in-progress | @claude — Started applying OpenSpec change `interactive-external-sources`, tests first
* 2026-12-11 | in-progress | @claude — Developer approved the group 1 tests in chat, with `IPOT` as the wiper control to cover `GetISRCData`
* 2026-12-11 | in-progress | @claude — Implemented registry, schedule and worker callbacks; `headless` 67/67 and `tsan` clean; `asan` blocked by a 1-byte `libngspice` leak on `external` sources, waiting for @developer decision
* 2026-12-11 | blocked | @claude — Task 5.1 (`asan`) waits for `TASK-010`, the patched `libngspice` overlay port chosen by @developer; resume after the merge by rebasing onto `develop`
* 2026-12-14 | audit | @claude — Rebased onto `develop` after `TASK-010` merged (PR #14); clean build with the patched `libngspice`: `asan` 67/67 with no suppression, `headless` 67/67, `tsan` 26/26; checklist ticked from the @antigravity review in `docs/sync/009`; waiting for its final sign-off and @developer approval
* 2026-12-14 | done | @antigravity — Audit signed off (`docs/sync/009` resolved) and approved by `@developer`; OpenSpec change `interactive-external-sources` archived as `openspec/changes/archive/2026-12-14-interactive-external-sources`
