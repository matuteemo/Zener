---
id: TASK-024
title: "Complete the base component library"
phase: mvp
sprint: sprint-03-component-library
module: library
owner: claude
auditor: antigravity
status: done
updated: 2026-12-23
signed_by: "@claude"
depends_on: [TASK-023]
openspec: complete-base-library
created: 2026-12-23
---

# TASK-024 — Complete the base component library

## Goal
The user builds and runs circuits with the seventeen components of the MVP library, whose semiconductors follow both their ideal equations and their real effects.

## Scope
* **In scope:** the OpenSpec change `complete-base-library`, in `openspec/changes/complete-base-library/`.
* **Out of scope:** what its `proposal.md` leaves out.

## Target Files
* `assets/library/`, `specs/schemas/`
* `modules/{contracts,library,schematic,session,ui}/`
* `tests/real_components/`

## Test First
* Test files: those of tasks 2.1 to 2.3 of the change
* Verification command: `cmake --preset debug && cmake --build --preset debug && ctest --preset debug --output-on-failure`

## Acceptance Criteria
* [x] Every scenario of the change has a test that passes, except those of the reference text (D8), whose tests `@developer` waived
* [x] The five presets pass
* [x] A rectifier, an astable and an op-amp stage work when drawn in the window of `zener`

## Audit Checklist
* [x] Respects `docs/Proposal.md` phase scope and module dependency graph
* [x] Core modules remain Qt-free and encapsulated (`AGENTS.md` §3)
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4), with the exceptions that `@developer` approved in the log
* [x] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-23 | in-progress | @claude — `@developer` approved the change in chat, with a single card, the UI started by `@claude` and adjusted later by `@antigravity`, and the changed line of `NetlistCompilerTests`. They also required ideal and real semiconductor behavior and the bandwidth of the op-amp, now in the change
* 2026-12-23 | in-progress | @claude — `@developer` approved the tests in chat, including the additions to the tests approved before
* 2026-12-23 | in-progress | @claude — `@developer` asked for movable and editable references, without tests (D8)
* 2026-12-23 | in-progress | @claude — `debug` and `release` 1203/1203, `headless` 772/772, `asan` 766/766, `tsan` 588/588, and no approved test changed. A temporary program drew three circuits in the real window (offscreen) with simulated mouse and keys: rectifier peak 4.32 V, astable 1.60 Hz, op-amp gain of 10 with 0.5 V at the input, at 92 to 100 % of real time
* 2026-12-23 | audit | @claude — Ready for the audit; `@developer` approved the result and its pull request in chat. `@antigravity` has no quota for now, so the audit waits
* 2026-12-23 | audit | @claude — Six tests check that something does not happen, so they passed against the stubs. `@developer` authorized to see them fail after the implementation instead: each one failed against a deliberate bug in a temporary copy (`DescriptorWithoutWiperReadsBackWithoutIt`, `SamePositionPublishesNothing`, `ArrowAtTheEndOfTheTravelEmitsNothing`, `ArrowsWithoutASelectedPotentiometerEmitNothing`, `ClickOnAStoppedButtonOnlySelectsIt`, `DragWhileStoppedMovesThePotentiometerAndNotItsWiper`)
* 2026-12-23 | done | @claude — `@antigravity` audited the change (`docs/sync/025`) and its corrections are in PR #43, where `@developer` approved one more label in `ParameterLabelTests`. `@developer` tried the window on a real display, approved the result and ordered to close the task
