---
id: TASK-021
title: "Draw components and wires by hand in a Qt window"
phase: mvp
sprint: sprint-02-ui-first-slice
module: ui
owner: claude
auditor: antigravity
status: todo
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
  * Junction dots, and a preview of the element that is being drawn.
  * `contracts::CircuitNets`, moved from `schematic` (design D6).
  * Program for manual tests that joins the canvas with `schematic` and `library`, with a panel for the netlist or its error.
  * An action to start again with an empty circuit.
* **Out of scope:**
  * Zoom and panning, which belong to the `zener-ui` change.
  * Moving or deleting elements, *Undo/Redo*, and saving or opening files.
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
  4. Net colors and junction dots follow the `ui` spec.
* Verification command: `cmake --preset debug && cmake --build --preset debug && ctest --preset debug -R "WiringCanvasTests" --output-on-failure`

## Acceptance Criteria
* [ ] `@developer` drew these cases by hand and approved the result: wire between two pins, T junction, crossing, corner on another wire, overlapping segments, rotated component and loose wire
* [ ] The canvas links `contracts` and Qt, and neither `schematic` nor `library`
* [ ] The tests pass under `debug` and `release`, and `headless` builds without Qt

## Audit Checklist
* [ ] The canvas fits the `zener-ui` change of `@antigravity`
* [ ] Covers the delta spec of `ui` that task 9.1 writes
* [ ] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [ ] Module encapsulation holds and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-22 | todo | @claude — Created on @developer order, to try the wiring by hand and start the graphical interface
* 2026-12-22 | todo | @claude — 9.1: canvas agreed with @antigravity (`docs/sync/019`) and delta spec of `ui` written on @developer order. Waiting for @developer to approve the spec
* 2026-12-22 | todo | @claude — @developer approved the `ui` spec in chat and ordered the tests
