---
id: TASK-014
title: "Add the best-effort Real-time mode"
phase: mvp
sprint: sprint-01b-sim-live-hardening
module: sim
owner: claude
auditor: antigravity
status: done
updated: 2026-12-23
signed_by: "@claude"
depends_on: ["TASK-012", "TASK-013"]
openspec: "define-sim-module-spec"
created: 2026-12-21
---

# TASK-014 — Add the best-effort Real-time mode

## Goal
Implement *Real-time* mode: a timestep limit that adapts to the load through `GetSyncData`, with a relaxed tolerance (design D6).

## Scope
* **In scope:**
  * A limit that starts at 20 us, grows towards 100 us while the run lags behind the clock and returns to 20 us when it keeps up. Its constants are tuned here on the reference ladder.
  * The 2 us limit of `TASK-013` takes precedence, and a step is never raised above the one ngspice proposes.
  * `.options reltol=1e-2` inserted after the title line, so an explicit `reltol` in the netlist prevails.
  * Removal of the temporary `real_time` error of `TASK-012`.
  * Measurements with 200 and 300 ladder sections, with and without `set_input`, recorded in the status log.
* **Out of scope:**
  * Changing the mode during a run.
  * Guaranteeing real time for every circuit; a saturated run continues in slow motion.

## Target Files
* `modules/sim/src/worker/StepLimiter.hpp`
* `modules/sim/src/worker/WallClockPacer.hpp`
* `modules/sim/src/worker/LiveSession.hpp`
* `modules/sim/src/worker/LiveSession.cpp`
* `modules/sim/src/worker/SpiceWorkerEngine.cpp`
* `modules/sim/tests/StepLimiterTests.cpp`
* `modules/sim/tests/RealTimeModeTests.cpp`
* `modules/sim/tests/WallClockSessionTests.cpp`
* `modules/sim/tests/SimIpcIntegrationTests.cpp`
* `modules/sim/CMakeLists.txt`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. Limit logic with a simulated clock and no ngspice: it grows under lag, returns to 20 us on pace, stays between 20 and 100 us and does not oscillate under a steady load.
  2. On `heavy_load_ladder.cir`, *Real-time* (100 us maximum step) is faster than *Accurate* (20 us), with amplitudes at `out` and `t3` within 5 % of the *Accurate* run and no convergence abort.
  3. A saturated circuit keeps running, no step exceeds 100 us and the reported speed is below 100 %.
  4. The RC response of `TASK-013` stays within 2 % in *Real-time* mode.
  5. The speed is 0 with the state running during the first 250 ms after a start or a resume, and 0 after a failure. Both already work, so each is seen failing under a targeted mutation.
* Verification command: `cmake --build --preset headless && ctest --preset headless -R "StepLimiterTests|RealTimeModeTests|WallClock|SimIpcIntegrationTests" --output-on-failure`

## Acceptance Criteria
* [x] *Real-time* mode is faster than *Accurate* on the heavy load, within 5 % of its amplitudes
* [x] A saturated run is best effort and reports its real speed
* [x] Input changes meet the 2 % limit. If they cannot, the change returns to `@developer` before the spec is frozen
* [x] Passes under `headless` and `asan`; the limit logic also under `tsan`

## Audit Checklist
* [x] Covers `Execution modes`, `Real-time mode` and `Real-time mode is best effort` of the `sim` spec, and the warm-up and failure readings of the speed
* [x] Speed assertions compare both modes instead of fixing a percentage
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] `libngspice` stays isolated in `sim_worker`, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-21 | todo | @claude — Created from group 5 of `openspec/changes/define-sim-module-spec/tasks.md`, on @developer order
* 2026-12-22 | in-progress | @claude — `@developer` approved in chat the change `define-sim-module-spec`, its tests and the edits of existing tests, and ordered the implementation in one pull request with one commit for each task
* 2026-12-22 | audit | @claude — Implemented on `feat/sim-live-hardening`: 200 sections at 99.6 % and 300 at 85-96 % of real time; amplitude errors up to 2.8 % at `t3`; RC error 0.1 %. With `set_input` the figures are similar
* 2026-12-23 | done | @claude — @developer approved the task in chat, after the @antigravity audit (`docs/sync/024`) passed its checklist. Its two step-limit cases (`SLH-03`) were fixed in PR #36
