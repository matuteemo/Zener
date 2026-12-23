---
id: TASK-013
title: "Limit the timestep while an input change ramps"
phase: mvp
sprint: sprint-01b-sim-live-hardening
module: sim
owner: claude
auditor: antigravity
status: done
updated: 2026-12-23
signed_by: "@claude"
depends_on: ["TASK-008"]
openspec: "define-sim-module-spec"
created: 2026-12-21
---

# TASK-013 — Limit the timestep while an input change ramps

## Goal
Keep ngspice from crossing the 10 us ramp of a `set_input` in one step, by limiting the timestep through `GetSyncData` (design D5).

## Scope
* **In scope:**
  * `GetSyncData` registered in live mode, limiting the next step to 2 us while any input ramp is active.
  * The callback acts only when `loc` is 0, always returns 0 and only lowers the proposed step.
* **Out of scope:**
  * The adaptive limit of *Real-time* mode (`TASK-014`).
  * The batch input schedule, which keeps its behavior.

## Target Files
* `modules/sim/src/worker/SpiceWorkerEngine.cpp`
* `modules/sim/src/worker/ExternalSourceRegistry.hpp`
* `modules/sim/tests/InputTransition.hpp`
* `modules/sim/tests/InputTransitionTests.cpp`
* `modules/sim/CMakeLists.txt`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. In a live resistive divider whose maximum step is longer than the ramp, a change from 0 to 5 V streams samples strictly between the initial and the final value.
  2. In *Accurate* mode, an RC with a 100 us time constant and 5 V jumps stays within 2 % of the jump from its analytical response to the 10 us ramp.
* Verification command: `cmake --build --preset headless && ctest --preset headless -R "InputTransitionTests|SimIpcIntegrationTests" --output-on-failure`

## Acceptance Criteria
* [x] Every live input change is resolved with steps of at most 2 us until its ramp ends
* [x] The RC response meets the 2 % limit in *Accurate* mode
* [x] Passes under `headless` and `asan`

## Audit Checklist
* [x] Covers `Resolved input transitions` of the `sim` spec in *Accurate* mode
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] `libngspice` stays isolated in `sim_worker`, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-21 | todo | @claude — Created from group 4 of `openspec/changes/define-sim-module-spec/tasks.md`, on @developer order
* 2026-12-22 | in-progress | @claude — `@developer` approved in chat the change `define-sim-module-spec`, its tests and the edits of existing tests, and ordered the implementation in one pull request with one commit for each task
* 2026-12-22 | audit | @claude — Implemented on `feat/sim-live-hardening`: steps of at most 2 us in a ramp; RC error from 4.8 % to 0.1 %
* 2026-12-23 | done | @claude — @developer approved the task in chat, after the @antigravity audit (`docs/sync/024`) passed its checklist.
