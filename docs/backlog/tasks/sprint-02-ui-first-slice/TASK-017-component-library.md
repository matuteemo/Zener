---
id: TASK-017
title: "Load the component library from descriptors"
phase: mvp
sprint: sprint-02-ui-first-slice
module: library
owner: claude
auditor: antigravity
status: done
updated: 2026-12-22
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
  * A function in `contracts` that replaces the placeholders of a text, shared with `TASK-018` and `TASK-020`.
  * Loading of the `*.json` files of a directory, without subdirectories, with errors that name the file.
  * Implementation of `IComponentResolver`.
  * Brightness from the forward current and the nominal current.
  * Five descriptors: `dc_source`, `resistor`, `switch`, `led` and `ground`, with the pins of D12 and the default values of D4.
* **Out of scope:**
  * Symbol graphics, which `zener-ui` draws.
  * The expression language, importers and third-party components.

## Target Files
* `modules/contracts/`
* `modules/library/`
* `assets/library/`
* `CMakeLists.txt`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. The shipped library resolves the five components, and every pin is on the 2540000 nm grid.
  2. Loading fails with the file name for a descriptor without pins, an unknown placeholder (in the model, the control or the light source), a repeated pin, a nominal current of 0 or below and a repeated identifier.
  3. An unknown identifier gives an empty result.
  4. With a nominal current of 20 mA, the brightness is 0.5 at 10 mA, 1 at 40 mA and 0 at 5 mA in reverse.
  5. Placeholders are replaced by their values, and one without a value or a closing brace fails with its name.
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless -R "ContractsPlaceholderTests|ComponentLibraryTests|LightOutputTests" --output-on-failure`

## Acceptance Criteria
* [x] A component is added with a file, without compiling
* [x] The five descriptors conform to `component.json`
* [x] Passes under `headless`, `asan` and `tsan`

## Audit Checklist
* [x] Covers the `library` spec and the placeholder requirement of `contracts`
* [x] `library` depends only on `contracts`
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] Module encapsulation holds, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-21 | todo | @claude — Created from group 4 of `openspec/changes/add-session-core/tasks.md`, on @developer order
* 2026-12-22 | todo | @claude — Placeholder function in `contracts`, three new load rejections, file rules and default values, decided by @developer in chat
* 2026-12-22 | in-progress | @claude — Tests of 4.1 started on @developer order
* 2026-12-22 | in-progress | @claude — Tests of 4.1 approved by @developer in chat, after the 38 new `headless` tests were seen failing against stubs
* 2026-12-22 | in-progress | @claude — 4.3 implemented; all tests pass: `headless` 278, `asan` 274, `tsan` 209
* 2026-12-22 | audit | @claude — `debug` and `release` also pass, 280 tests each; ready for the @antigravity audit
* 2026-12-22 | done | @claude — @antigravity audit passed with no defects (`docs/sync/018`); approved by @developer in chat
