---
id: TASK-017
title: "Load the component library from descriptors"
phase: mvp
sprint: sprint-02-ui-first-slice
module: library
owner: claude
auditor: antigravity
status: todo
updated: 2026-12-21
signed_by: "@claude"
depends_on: ["TASK-016"]
openspec: "add-session-core"
created: 2026-12-21
---

# TASK-017 — Load the component library from descriptors

## Goal
Load components from JSON files, resolve them by identifier and compute the light output of an LED (design D4, D12).

## Scope
* **In scope:**
  * Loading of a directory of descriptors, with errors that name the file.
  * Implementation of `IComponentResolver`.
  * Brightness from the forward current and the nominal current.
  * Five descriptors: `dc_source`, `resistor`, `switch`, `led` and `ground`, with the pins of D12.
* **Out of scope:**
  * Symbol graphics, which `zener-ui` draws.
  * The expression language, importers and third-party components.

## Target Files
* `modules/library/`
* `assets/library/`
* `CMakeLists.txt`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. The shipped library resolves the five components, and every pin is on the 2540000 nm grid.
  2. A descriptor without pins, an unknown placeholder and a repeated identifier each make loading fail with the file name.
  3. An unknown identifier gives an empty result.
  4. With a nominal current of 20 mA, the brightness is 0.5 at 10 mA, 1 at 40 mA and 0 at 5 mA in reverse.
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless -R "ComponentLibraryTests|LightOutputTests" --output-on-failure`

## Acceptance Criteria
* [ ] A component is added with a file, without compiling
* [ ] The five descriptors conform to `component.json`
* [ ] Passes under `headless`, `asan` and `tsan`

## Audit Checklist
* [ ] Covers the `library` spec
* [ ] `library` depends only on `contracts`
* [ ] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [ ] Module encapsulation holds, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-21 | todo | @claude — Created from group 4 of `openspec/changes/add-session-core/tasks.md`, on @developer order
