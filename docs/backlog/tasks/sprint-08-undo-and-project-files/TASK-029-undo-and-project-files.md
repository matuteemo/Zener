---
id: TASK-029
title: "Undo, redo and project files"
phase: mvp
sprint: sprint-08-undo-and-project-files
module: session
owner: claude
auditor: antigravity
status: done
updated: 2026-12-29
signed_by: "@claude"
depends_on: []
openspec: add-undo-and-project-files
created: 2026-12-27
---

# TASK-029 — Undo, redo and project files

## Goal
The user reverts any change of the circuit, and starts, opens and saves projects without losing work.

## Scope
* **In scope:** the OpenSpec change `add-undo-and-project-files`, in `openspec/changes/archive/2026-12-29-add-undo-and-project-files/`. Group 5 belongs to `antigravity`.
* **Out of scope:** what its `proposal.md` leaves out.

## Target Files
* `specs/schemas/{commands,project}.json`
* `modules/{contracts,schematic,session,ui}/`
* `apps/zener/`

## Test First
* Test files: those of tasks 1.1, 2.1, 3.1, 4.1 and 5.1 of the change
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless --output-on-failure`

## Acceptance Criteria
* [x] Every critical scenario of the change has a test that passes
* [x] The five presets pass
* [x] In the window of `zener`, a saved project opens with the same circuit, and files changed outside are not overwritten without asking. Checked offscreen, with the real window, session, files and `ngspice`

## Audit Checklist
* [x] Respects `docs/Proposal.md` phase scope and module dependency graph
* [x] Core modules remain Qt-free and encapsulated (`AGENTS.md` §3)
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4), with the exceptions that `@developer` approves in the log
* [x] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-27 | in-progress | @claude — `@developer` approved the change in chat with the eight points of its proposal, and ordered to commit it and start with the tests
* 2026-12-27 | in-progress | @claude — test of task 1.1 written, waiting for `@developer`. Under `headless`, it is the only one of the 127 tests of `contracts` that fails. The commands and `project.json` get no test of their own: their code is generated from the schemas, so those tests would pass from the start
* 2026-12-27 | in-progress | @claude — `@developer` approved the test of 1.1 and the five new samples of `everyCommand()` in `SampleFormats.hpp`. Group 1 is implemented, with `headless` and `debug` in green. Until groups 3 and 4, the session rejects the five commands with `command_unavailable`
* 2026-12-27 | in-progress | @claude — tests of task 2.1 written in `RestoredCircuitTests.cpp`, waiting for `@developer`. Under `headless`, the 8 cases fail against the empty `Schematic::restore`. The spec gets the scenario of the probes that exchanged their names, which a plain replay of the commands would reject
* 2026-12-27 | in-progress | @claude — `@developer` approved the 8 cases of task 2.1 and decided that a parameter added to the library after saving takes its default value. `RestoreComponentWithoutAParameterGivesItsDefault` is written for it and waits for `@developer`
* 2026-12-27 | in-progress | @claude — `@developer` approved the test of the default values. Group 2 is implemented in `Restoration.cpp`, with `headless` in green
* 2026-12-27 | in-progress | @claude — tests of task 3.1 written in `SessionHistoryTests.cpp`, waiting for `@developer`. `project()` starts with `canUndo` and `canRedo`; `path` and `modified` come with group 4
* 2026-12-27 | in-progress | @claude — `@developer` approved the tests of 3.1. Group 3 is implemented: under `headless` and `debug`, every test passes except `UndoSkipsWhatDoesNotChangeTheCircuit`, whose setup moves the LED, which disconnects it and prevents the simulation from starting. Its correction waits for `@developer`
* 2026-12-27 | in-progress | @claude — `@developer` approved moving the oscilloscope instead of the LED in `UndoSkipsWhatDoesNotChangeTheCircuit`. Group 3 is finished
* 2026-12-27 | in-progress | @claude — tests of task 4.1 written in `SessionProjectTests.cpp` and `SessionSavedProjectTests.cpp`, waiting for `@developer`. `apps/zener/main.cpp` passes the store to the session, because the window does not build without it
* 2026-12-28 | in-progress | @claude — `@developer` approved the tests of 4.1, `modified` in `UndoPublishesTheProjectOnlyWhenItsValueChanges` and the lines of `apps/zener/main.cpp`. Group 4 is implemented, with `headless` and `debug` in green
* 2026-12-29 | in-progress | @claude — group 5 by `@antigravity` reviewed, with its two findings corrected. Its 21 tests were run against the previous window and all fail there; `@developer` authorized adding them to the record of red tests. After the audit of groups 1 to 4, `@developer` approved `UndoSkipsSettingsThatReturnToTheirValue`, and its correction is implemented
* 2026-12-29 | in-progress | @claude — `@developer` tried the window on a real screen and asked for dialogs that can be moved. GNOME attaches the modal ones to the main window, so `apps/zener` disables the Wayland interface that announces them. `@developer` checked it and approved the change without a test
* 2026-12-29 | done | @claude — audit `docs/sync/038` closed. `@developer` ordered to archive the change and close the task in the pull request of the implementation, before its merge
