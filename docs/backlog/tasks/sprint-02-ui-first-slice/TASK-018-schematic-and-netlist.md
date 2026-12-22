---
id: TASK-018
title: "Model the circuit and compile its netlist"
phase: mvp
sprint: sprint-02-ui-first-slice
module: schematic
owner: claude
auditor: antigravity
status: done
updated: 2026-12-22
signed_by: "@claude"
depends_on: ["TASK-016", "TASK-017"]
openspec: "add-session-core"
created: 2026-12-21
---

# TASK-018 — Model the circuit and compile its netlist

## Goal
Hold components and wires, find which pins are connected and compile the SPICE netlist of a live run (design D5, D6, D12).

## Scope
* **In scope:**
  * Placement of components and wires, with their validation.
  * Connectivity from integer coordinates: shared points, T junctions, corners, overlaps and rotated pins. The net of each pin and wire is public (design D6).
  * Netlist with `.save none` and `.tran 20u 1e6 0 20u`, always equal for the same circuit.
  * Placeholders replaced with the function of `contracts` that `TASK-017` adds.
  * Ground recognized by the reserved library identifier `ground` (design D5).
  * Compilation errors for a missing ground, a circuit of only grounds and an unconnected pin, which is the only pin of its net.
  * Rejection of commands built in memory that their schema forbids, and of pins that do not fit in 64 bits.
* **Out of scope:**
  * The window to draw circuits by hand, which is `TASK-021`.
  * Moving or deleting elements, *Undo/Redo* and ERC.
  * The 100 us maximum step of *Real-time* mode.
  * The LED current of the sample circuit, which `TASK-020` checks with the real worker.

## Target Files
* `modules/schematic/`
* `CMakeLists.txt`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. Repeated references and UUIDs (both in any letter case), invalid references, unknown components or parameters, diagonal wires, pins out of range and values that the schema forbids are rejected, and the circuit does not change.
  2. Pins joined by a wire, a T junction, a corner on another wire or overlapping segments share a net; wires that cross where neither has a point do not.
  3. A pin at (-5080000, 0) of a component rotated 90 degrees connects at (0, -5080000).
  4. The same commands on two empty circuits give identical serialized circuits and netlists.
  5. Each invalid circuit fails with an error that describes its cause, also when a wire on the pin reaches no other pin.
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless -R "SchematicTests|ConnectivityTests|NetlistCompilerTests" --output-on-failure`

## Acceptance Criteria
* [x] The tests use a fake `IComponentResolver`, without `library`
* [x] No text of the user can add a line to the netlist
* [x] Passes under `headless`, `asan` and `tsan`

## Audit Checklist
* [x] Covers the `schematic` spec, except `Scenario: Sample circuit`, and the replay scenario of `contracts`
* [x] `schematic` depends only on `contracts`
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] Module encapsulation holds, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-21 | todo | @claude — Created from group 5 of `openspec/changes/add-session-core/tasks.md`, on @developer order
* 2026-12-22 | todo | @claude — UUIDs are compared without letter case, accepted by @developer after the `TASK-016` audit (`docs/sync/017`)
* 2026-12-22 | todo | @claude — Shared placeholder function, which adds the dependency on `TASK-017`, and reserved identifier `ground`, decided by @developer in chat
* 2026-12-22 | todo | @claude — Wires connect at all their points, a net with one pin is an error, and pins out of range and values forbidden by the schema are rejected, decided by @developer in chat
* 2026-12-22 | in-progress | @claude — 68 tests written on @developer order; all fail against the stubs in `headless`. Waiting for @developer to approve them
* 2026-12-22 | in-progress | @claude — @developer approved the 68 tests in chat and ordered the implementation
* 2026-12-22 | audit | @claude — Full suites pass: `headless` 346, `asan` 342, `tsan` 277; the 68 new tests also pass under `debug` and `release`, unchanged since the approval
* 2026-12-22 | done | @claude — @antigravity audit passed with no defects (`docs/sync/019`); full `debug` and `release` suites pass, 348 tests each; approved by @developer in chat
