---
id: TASK-020
title: "Build the session and the sample circuit"
phase: mvp
sprint: sprint-02-ui-first-slice
module: session
owner: claude
auditor: antigravity
status: done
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
  * The table of commands by state, and events only when something changes (design D15).
  * `UnknownElement` in `schematic`, and the text comparison without letter case moved from `schematic` and `sim` to `contracts` (design D16).
  * The measurements of design D17, repeated through `Session`.
  * `assets/sample_projects/switched_led.json`: the circuit as a list of commands, with a resistor of 220 ohm.
  * CMake links: `contracts` as `PUBLIC`; `schematic`, `library` and `sim` as `PRIVATE`.
* **Out of scope:**
  * `UndoStack`, transactions, the session server and MCP.
  * Threads: the caller drives the session.
  * `zener-ui` and `apps/zener`.

## Target Files
* `modules/session/`
* `modules/contracts/`, `modules/schematic/` and `modules/sim/`, only for design D16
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
  6. Each cell of the table of design D15, and the codes of design D16.
  7. A subscription that ends during an event or after the session, and a command without effect that publishes nothing.
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless -R "SessionTests|LiveCircuitTests|CircuitEditingTests|SpiceSimulatorTests" --output-on-failure`

## Acceptance Criteria
* [x] A file that links only `session` cannot include a header of `schematic`, `library` or `sim`
* [x] Both suites pass under `headless` and `asan`, and `SessionTests` also under `tsan`
* [x] Every scenario of the `session` spec has a test
* [x] The measurements of design D17 are recorded and within their limits, or `@developer` decided what to change

## Audit Checklist
* [x] Covers the `session` spec and `Scenario: Sample circuit` of `schematic`
* [x] The interface is the one agreed in `docs/sync/015`, plus the `nets()` query of `docs/sync/019`; any change goes through a sync note
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] Module encapsulation holds, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-21 | todo | @claude — Created from group 7 of `openspec/changes/add-session-core/tasks.md`, on @developer order
* 2026-12-22 | todo | @claude — `SimulationState` reused from `contracts` and UUIDs compared without letter case, accepted by @developer after the `TASK-016` audit (`docs/sync/017`)
* 2026-12-22 | todo | @claude — `nets()` query added, because @developer wants the color of each net in the final interface (`docs/sync/019`)
* 2026-12-22 | todo | @claude — Three editing commands added by the change `add-circuit-editing` (`TASK-022`)
* 2026-12-22 | todo | @claude — The current of a light is read with `ISimulator::latestCurrent`, added in `TASK-019`, decided by @developer in chat
* 2026-12-22 | todo | @claude — `Session` needs no `stop()` when it is destroyed: the destructor of `SpiceSimulator` does it (`TASK-019`)
* 2026-12-22 | todo | @claude — Commands by state, error codes, `UnknownElement` and the shared text comparison accepted by @developer in chat, who asked to measure them: design D15 to D17
* 2026-12-22 | in-progress | @claude — 114 tests written on @developer order: 106 in `SessionTests`, 7 in `LiveCircuitTests` and 1 in `CircuitEditingTests`. All fail against the stubs in `headless`. Waiting for @developer to approve them
* 2026-12-22 | in-progress | @claude — @developer approved the 114 tests and the interface in chat (`Event` as an enumeration, `Subscription` as a shared pointer, `code` as text) and ordered the implementation
* 2026-12-22 | in-progress | @claude — Implemented; the 114 tests pass unchanged since the approval. Full suites pass: `headless` 539, `asan` 535, `tsan` 439, `debug` and `release` 634 each. `LiveCircuitTests` also passes 10 times in a row under `headless`. The measurements of task 7.4 are pending
* 2026-12-22 | in-progress | @claude — Measurements of design D17 repeated through `Session` on @developer order (task 7.4): every limit is met, so no decision changes
* 2026-12-22 | audit | @claude — Pull request ordered by @developer. The run against stubs was repeated before the commit, because the commit hook had recorded only one of the failing tests: the 113 tests of `session` fail again
* 2026-12-22 | audit | @claude — The @antigravity audit found no defects (`docs/sync/023`). While verifying it, @claude found that no test covered a subscription made from an event. @developer ordered that test and approved it in chat; it fails if `publish()` does not copy the list of listeners, and the code does not change
* 2026-12-22 | done | @claude — @developer approved the task in chat, after the @antigravity audit (`docs/sync/023`) found no defects
