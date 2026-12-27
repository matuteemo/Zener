---
id: TASK-028
title: "Add DC and AC supplies with a single pin"
phase: mvp
sprint: sprint-07-single-pin-supplies
module: schematic
owner: claude
auditor: antigravity
status: done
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
* **In scope:** the OpenSpec change `add-single-pin-supplies`, in `openspec/changes/archive/2026-12-27-add-single-pin-supplies/`. Group 3 belongs to `antigravity`.
* **Out of scope:** what its `proposal.md` leaves out.

## Target Files
* `specs/schemas/component.json`
* `assets/library/{dc_supply,ac_supply}.json`
* `modules/{contracts,library,schematic,ui}/`

## Test First
* Test files: those of tasks 1.1, 2.1 and 3.1 of the change
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless --output-on-failure`

## Acceptance Criteria
* [x] Every scenario of the change has a test that passes. Three have no test of their own and rely on the general ones: the amplifier without ground, the internal resistance of zero and the value edited with a double click
* [x] The five presets pass
* [x] In the window of `zener`, the band-pass filter fed with the supplies has the same gain at 100 Hz as with two-pin sources, within 1 %

## Audit Checklist
* [x] Respects `docs/Proposal.md` phase scope and module dependency graph
* [x] Core modules remain Qt-free and encapsulated (`AGENTS.md` §3)
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4), with the exceptions that `@developer` approves in the log
* [x] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-26 | todo | @claude — `@developer` approved the change in chat with the four points of its proposal. The order to start is pending
* 2026-12-26 | in-progress | @claude — `@developer` ordered to commit the proposal and start with the tests of task 1.1
* 2026-12-26 | in-progress | @claude — tests of task 1.1 written, waiting for `@developer`. Under `headless`, the 2 cases of the new ground rule fail. The other 1333 pass, 14 optional measurements included. Among them are 2 new ones that passed from the start: a descriptor without the field, whose code is generated from the schema, and the amplifier that is not a ground, which protects a behavior that must stay
* 2026-12-27 | in-progress | @claude — `@developer` approved the tests of task 1.1 in chat. Task 1.3 is implemented without changing any test, and the 1321 tests of `headless` pass (the 14 optional measurements were not repeated)
* 2026-12-27 | in-progress | @claude — tests of task 2.1 written, waiting for `@developer`. Under `headless`, the 10 new cases fail because the library has neither supply, and the other 1321 pass. Four simulations were merged into two after `@developer` asked in chat for critical tests only. `CircuitRun.hpp` now adds the ground component only when a part uses the node 0, so that a circuit without one can be simulated. They fix one point that the spec leaves open: the pin is 5.08 mm below the origin
* 2026-12-27 | in-progress | @claude — `@developer` approved the 10 tests of task 2.1 in chat, and ordered to delete the 2 tests of group 1 that passed from the start. Task 2.3 is implemented without changing any other test, and the 1329 tests of `headless` pass (the 14 optional measurements were not repeated). Group 3 can start (`docs/sync/035`)
* 2026-12-27 | in-progress | @antigravity — group 3 implemented after `@developer` approved its tests in chat, as reported in `docs/sync/035`
* 2026-12-27 | in-progress | @claude — task 4.1: every test passes in the five presets, `headless` 1329, `debug` 2110, `release` 2110, `asan` 1322 and `tsan` 1322. The optional measurements were not repeated. Task 4.2, with a temporary program that runs the real window, session and `ngspice` offscreen: the filter has a gain of 0.980902 at 100 Hz with the supplies and with the sources of two pins. Not checked on a real screen. Task 4.3: no violation of the boundaries, one finding of low severity about the color of the dots (`[SUP-05]` in `docs/sync/035`), and audit requested in `docs/sync/036`
* 2026-12-27 | in-progress | @claude — `@antigravity` fixed `[SUP-05]` and audited groups 1 and 2 without findings (`docs/sync/036`). After the fix, the dots have the color of the symbol and 841 interface tests pass in `debug` and in `release`. Task 4.3 done, no finding open
* 2026-12-27 | in-progress | @claude — `@developer` checked the supplies and the test probes on a real screen and accepted them, and asked for marks that stay upright in every rotation. Added to the spec and as tasks 3.4 and 3.5, requested in `docs/sync/035` (`[SUP-06]`)
* 2026-12-27 | in-progress | @claude — `@antigravity` implemented tasks 3.4 and 3.5 after `@developer` approved the test in chat (`docs/sync/035`). Drawn in the four rotations, both marks stay upright. Every test passes in the five presets: `headless` 1329, `debug` 2112, `release` 2112, `asan` 1322 and `tsan` 1322
* 2026-12-27 | done | @claude — `@developer` ordered to archive the change and close the task in the pull request of the implementation, before its merge
