---
id: TASK-028
title: "Add DC and AC supplies with a single pin"
phase: mvp
sprint: sprint-07-single-pin-supplies
module: schematic
owner: claude
auditor: antigravity
status: in-progress
updated: 2026-12-27
signed_by: "@claude"
depends_on: []
openspec: add-single-pin-supplies
created: 2026-12-26
---

# TASK-028 — Add DC and AC supplies with a single pin

## Goal
The user feeds an exact point of the circuit with one pin, and sets the polarity as a value.

## Scope
* **In scope:** the OpenSpec change `add-single-pin-supplies`. Group 3 belongs to `antigravity`.
* **Out of scope:** what its `proposal.md` leaves out.

## Target Files
* `specs/schemas/component.json`
* `assets/library/{dc_supply,ac_supply}.json`
* `modules/{contracts,library,schematic,ui}/`

## Test First
* Test files: those of tasks 1.1, 2.1 and 3.1 of the change
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless --output-on-failure`

## Acceptance Criteria
* [ ] Every scenario of the change has a test that passes
* [ ] The five presets pass
* [ ] In the window of `zener`, the band-pass filter fed with the supplies has the same gain at 100 Hz as with two-pin sources, within 1 %

## Audit Checklist
* [ ] Respects `docs/Proposal.md` phase scope and module dependency graph
* [ ] Core modules remain Qt-free and encapsulated (`AGENTS.md` §3)
* [ ] Tests written first and untouched to force a pass (`AGENTS.md` §4), with the exceptions that `@developer` approves in the log
* [ ] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-26 | todo | @claude — `@developer` approved the change in chat with the four points of its proposal. The order to start is pending
* 2026-12-26 | in-progress | @claude — `@developer` ordered to commit the proposal and start with the tests of task 1.1
* 2026-12-26 | in-progress | @claude — tests of task 1.1 written, waiting for `@developer`. Under `headless`, the 2 cases of the new ground rule fail. The other 1333 pass, 14 optional measurements included. Among them are 2 new ones that passed from the start: a descriptor without the field, whose code is generated from the schema, and the amplifier that is not a ground, which protects a behavior that must stay
* 2026-12-27 | in-progress | @claude — `@developer` approved the tests of task 1.1 in chat. Task 1.3 is implemented without changing any test, and the 1321 tests of `headless` pass (the 14 optional measurements were not repeated)
* 2026-12-27 | in-progress | @claude — tests of task 2.1 written, waiting for `@developer`. Under `headless`, the 10 new cases fail because the library has neither supply, and the other 1321 pass. Four simulations were merged into two after `@developer` asked in chat for critical tests only. `CircuitRun.hpp` now adds the ground component only when a part uses the node 0, so that a circuit without one can be simulated. They fix one point that the spec leaves open: the pin is 5.08 mm below the origin
* 2026-12-27 | in-progress | @claude — `@developer` approved the 10 tests of task 2.1 in chat, and ordered to delete the 2 tests of group 1 that passed from the start. Task 2.3 is implemented without changing any other test, and the 1329 tests of `headless` pass (the 14 optional measurements were not repeated). Group 3 can start (`docs/sync/035`)
