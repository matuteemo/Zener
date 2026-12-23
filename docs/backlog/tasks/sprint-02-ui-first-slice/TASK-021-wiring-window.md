---
id: TASK-021
title: "Draw components and wires by hand in a Qt window"
phase: mvp
sprint: sprint-02-ui-first-slice
module: ui
owner: claude
auditor: antigravity
status: done
updated: 2026-12-22
signed_by: "@claude"
depends_on: ["TASK-015", "TASK-018"]
openspec: "add-session-core"
created: 2026-12-22
---

# TASK-021 — Draw components and wires by hand in a Qt window

## Goal
Let `@developer` try the wiring by hand and start the graphical interface with a canvas that `zener-ui` keeps (design D14).

## Scope
* **In scope:**
  * Canvas in `modules/ui`: grid, the five components of the library with rotation, wires drawn point by point, and one color per net.
  * Zoom, movement of the view, and selection with a click, `Ctrl` and a box.
  * Junction dots, and a preview of the element that is being drawn.
  * `contracts::CircuitNets`, moved from `schematic` (design D6).
  * Program for manual tests that joins the canvas with `schematic` and `library`, with a panel for the netlist or its error.
  * An action to start again with an empty circuit.
* **Out of scope:**
  * Moving or deleting elements and editing parameters, which are `TASK-022`.
  * *Undo/Redo*, and saving or opening files.
  * Simulation: *Play / Pause / Stop*, switch operation and LED brightness.
  * Final look, themes and icons, which belong to `@antigravity`.

## Target Files
* `modules/ui/`
* `modules/contracts/` and `modules/schematic/`, only to move the struct of the nets
* `tests/manual/wiring_window/`
* `CMakeLists.txt`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. Clicks snap to the grid and emit a placement or a wire with the expected coordinates and rotation.
  2. A wire drawn to a point that is not aligned gets a corner, so no segment is diagonal.
  3. Cancelling a wire emits nothing.
  4. Net colors, junction dots, selection and view follow the `ui` spec.
* Verification command: `cmake --preset debug && cmake --build --preset debug && ctest --preset debug -R "WiringCanvasTests" --output-on-failure`

## Acceptance Criteria
* [x] `@developer` drew these cases by hand and approved the result: wire between two pins, T junction, crossing, corner on another wire, overlapping segments, rotated component and loose wire
* [x] The canvas links `contracts` and Qt, and neither `schematic` nor `library`
* [x] The tests pass under `debug` and `release`, and `headless` builds without Qt

## Audit Checklist
* [x] The canvas fits the `zener-ui` change of `@antigravity`
* [x] Covers the delta spec of `ui` that task 9.1 writes
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] Module encapsulation holds and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-22 | todo | @claude — Created on @developer order, to try the wiring by hand and start the graphical interface
* 2026-12-22 | todo | @claude — 9.1: canvas agreed with @antigravity (`docs/sync/019`) and delta spec of `ui` written on @developer order. Waiting for @developer to approve the spec
* 2026-12-22 | todo | @claude — @developer approved the `ui` spec in chat and ordered the tests
* 2026-12-22 | in-progress | @claude — 42 tests written; all fail against the stubs in `debug` and `release`. Waiting for @developer to approve them
* 2026-12-22 | in-progress | @claude — @developer approved the 42 tests in chat and ordered the implementation
* 2026-12-22 | in-progress | @claude — 9.4 implemented; full suites pass: `debug` and `release` 390, `headless` 346, `asan` 342, `tsan` 277. Waiting for @developer to try the wiring by hand (9.5)
* 2026-12-22 | in-progress | @claude — @developer tried the window: a wire must also end on another wire. Zoom, movement, selection and colors without repetition added to the scope, and the test of a click on another wire can change; moving, deleting and parameters go to `TASK-022`. Decided by @developer in chat
* 2026-12-22 | in-progress | @claude — 9.5: 21 tests written and one changed; the 22 fail in `debug`. Waiting for @developer to approve them
* 2026-12-22 | in-progress | @claude — 9.6: @developer approved the 22 tests in chat, to implement them
* 2026-12-22 | in-progress | @claude — 9.7 implemented; full suites pass under `debug`, `release` and `headless`. Waiting for @developer to try the window by hand (9.8)
* 2026-12-22 | audit | @claude — 9.8: @developer tried the window and approved it in chat. Suites: `debug` and `release` 411, `headless` 346
* 2026-12-22 | done | @claude — @antigravity audit passed with no defects (`docs/sync/022`); approved by @developer in chat
