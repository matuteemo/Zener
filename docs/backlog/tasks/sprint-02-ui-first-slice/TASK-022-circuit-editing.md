---
id: TASK-022
title: "Move, delete and edit the elements of a circuit"
phase: mvp
sprint: sprint-02-ui-first-slice
module: schematic
owner: claude
auditor: antigravity
status: done
updated: 2026-12-22
signed_by: "@claude"
depends_on: ["TASK-021"]
openspec: "add-circuit-editing"
created: 2026-12-22
---

# TASK-022 — Move, delete and edit the elements of a circuit

## Goal
Correct a drawing without starting again, and use components with real values.

## Scope
* **In scope:**
  * Commands to move, delete and change parameters, from the schema to the canvas.
  * Wires that follow the component that moves (design D2).
  * Parameters of real components: source, switch and LED (design D4).
  * Dialog to edit the parameters of a component.
* **Out of scope:**
  * *Undo/Redo*: a deleted element cannot be recovered. Accepted by `@developer`.
  * The `session` part, which `TASK-020` implements.
  * Rotating placed components, copy and paste, and prefixes such as `4.7k`.

## Target Files
* `specs/schemas/`, `tools/`, `assets/library/`
* `modules/contracts/`, `modules/library/`, `modules/schematic/`, `modules/ui/`
* `tests/manual/wiring_window/`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. A moved component keeps the wires that end on it, without diagonal segments and without gathering corners.
  2. A rejected command changes nothing.
  3. The internal resistances change the result of a real simulation as expected, and the sample circuit keeps its current.
  4. Each gesture emits one command, and a cancelled gesture emits none.
* Verification command: `cmake --preset debug && cmake --build --preset debug && ctest --preset debug -R "Contracts|Library|CircuitEditing|RealComponent|WiringCanvas|ParameterDialog" --output-on-failure`

## Acceptance Criteria
* [x] `@developer` moved, deleted and edited components by hand and approved the result
* [x] No test approved before changes
* [x] The full suites of the five presets pass

## Audit Checklist
* [x] Covers the specs of `add-circuit-editing`, except the one of `session`
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] Module encapsulation holds, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-22 | todo | @claude — Created on @developer order after trying the wiring window. Waiting for @developer to approve `add-circuit-editing`
* 2026-12-22 | in-progress | @claude — 1.1: @developer approved `add-circuit-editing` in chat and ordered the tests
* 2026-12-22 | in-progress | @claude — 2.1 to 2.3: 88 new test instances in `debug`; 79 fail against the stubs and 9 of `contracts` pass, because the generator already supports the new commands. Waiting for @developer to approve them
* 2026-12-22 | in-progress | @claude — 2.4: @developer approved the tests in chat and ordered the implementation
* 2026-12-22 | in-progress | @claude — 3.1 and 3.2: implemented without changing the approved tests; the suites of the five presets pass. Waiting for the manual test of @developer (4.1)
* 2026-12-22 | audit | @claude — 4.1: @developer tried the window and approved it, and ordered one more test, for an extra point on a straight wire. It fails without its fix and passes with it
* 2026-12-22 | done | @claude — @antigravity audit passed with no defects (`docs/sync/022`); approved by @developer in chat
