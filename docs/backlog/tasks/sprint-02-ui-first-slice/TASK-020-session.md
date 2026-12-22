---
id: TASK-020
title: "Build the session and the sample circuit"
phase: mvp
sprint: sprint-02-ui-first-slice
module: session
owner: claude
auditor: antigravity
status: todo
updated: 2026-12-22
signed_by: "@claude"
depends_on: ["TASK-017", "TASK-018", "TASK-019", "TASK-022"]
openspec: "add-session-core"
created: 2026-12-21
---

# TASK-020 — Build the session and the sample circuit

## Goal
Deliver the single entry point that `zener-ui` uses, and prove it with the sample circuit on the real worker (design D8, D10, D13).

## Scope
* **In scope:**
  * `ISession` and `Session`: the ten commands, the three queries, the three events and `advance()`. `SimulationView` uses `contracts::SimulationState`.
  * The brightness of a light comes from `ISimulator::latestCurrent` with the `light` source of its descriptor. `session` does not know the `#branch` suffix of ngspice (design D7).
  * Error codes of the design. A rejected command changes nothing and publishes no event.
  * `assets/sample_projects/switched_led.json`: the circuit as a list of commands.
  * CMake links: `contracts` as `PUBLIC`; `schematic`, `library` and `sim` as `PRIVATE`.
* **Out of scope:**
  * `UndoStack`, transactions, the session server and MCP.
  * Threads: the caller drives the session.
  * `zener-ui` and `apps/zener`.

## Target Files
* `modules/session/`
* `assets/sample_projects/switched_led.json`
* `CMakeLists.txt`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. With a fake simulator: states, error codes, circuit locked during a run, switch position kept between runs, switch found by its UUID in any letter case, events after the change, and end of a subscription.
  2. With the real worker: the sample loads five components and closing the switch raises the LED from below 0.01 to 0.64, within 0.01, without a restart.
  3. The LED current of the sample circuit is within 1 % of 12.75 mA.
  4. A killed worker gives the failed state, and a new run can start.
  5. Stopping with a suspended worker returns within 250 ms.
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless -R "SessionTests|LiveCircuitTests" --output-on-failure`

## Acceptance Criteria
* [ ] A file that links only `session` cannot include a header of `schematic`, `library` or `sim`
* [ ] Both suites pass under `headless` and `asan`, and `SessionTests` also under `tsan`
* [ ] Every scenario of the `session` spec has a test

## Audit Checklist
* [ ] Covers the `session` spec and `Scenario: Sample circuit` of `schematic`
* [ ] The interface is the one agreed in `docs/sync/015`, plus the `nets()` query of `docs/sync/019`; any change goes through a sync note
* [ ] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [ ] Module encapsulation holds, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-21 | todo | @claude — Created from group 7 of `openspec/changes/add-session-core/tasks.md`, on @developer order
* 2026-12-22 | todo | @claude — `SimulationState` reused from `contracts` and UUIDs compared without letter case, accepted by @developer after the `TASK-016` audit (`docs/sync/017`)
* 2026-12-22 | todo | @claude — `nets()` query added, because @developer wants the color of each net in the final interface (`docs/sync/019`)
* 2026-12-22 | todo | @claude — Three editing commands added by the change `add-circuit-editing` (`TASK-022`)
* 2026-12-22 | todo | @claude — The current of a light is read with `ISimulator::latestCurrent`, added in `TASK-019`, decided by @developer in chat
* 2026-12-22 | todo | @claude — `Session` needs no `stop()` when it is destroyed: the destructor of `SpiceSimulator` does it (`TASK-019`)
