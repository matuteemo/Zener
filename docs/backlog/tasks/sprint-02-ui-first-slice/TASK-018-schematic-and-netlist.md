---
id: TASK-018
title: "Model the circuit and compile its netlist"
phase: mvp
sprint: sprint-02-ui-first-slice
module: schematic
owner: claude
auditor: antigravity
status: todo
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
  * Connectivity from integer coordinates: shared points, T junctions and rotated pins.
  * Netlist with `.save none` and `.tran 20u 1e6 0 20u`, always equal for the same circuit.
  * Placeholders replaced with the function of `contracts` that `TASK-017` adds.
  * Ground recognized by the reserved library identifier `ground` (design D5).
  * Compilation errors for a missing ground, a circuit of only grounds and an unconnected pin.
* **Out of scope:**
  * Moving or deleting elements, *Undo/Redo* and ERC.
  * The 100 us maximum step of *Real-time* mode.
  * The LED current of the sample circuit, which `TASK-020` checks with the real worker.

## Target Files
* `modules/schematic/`
* `CMakeLists.txt`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. Repeated references and UUIDs (both in any letter case), invalid references, unknown components or parameters and diagonal wires are rejected, and the circuit does not change.
  2. Pins joined by a wire and by a T junction share a net; wires that only cross do not.
  3. A pin at (-5080000, 0) of a component rotated 90 degrees connects at (0, -5080000).
  4. The same commands on two empty circuits give identical serialized circuits and netlists.
  5. Each invalid circuit fails with an error that describes its cause.
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless -R "SchematicTests|ConnectivityTests|NetlistCompilerTests" --output-on-failure`

## Acceptance Criteria
* [ ] The tests use a fake `IComponentResolver`, without `library`
* [ ] No text of the user can add a line to the netlist
* [ ] Passes under `headless`, `asan` and `tsan`

## Audit Checklist
* [ ] Covers the `schematic` spec, except `Scenario: Sample circuit`, and the replay scenario of `contracts`
* [ ] `schematic` depends only on `contracts`
* [ ] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [ ] Module encapsulation holds, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-21 | todo | @claude — Created from group 5 of `openspec/changes/add-session-core/tasks.md`, on @developer order
* 2026-12-22 | todo | @claude — UUIDs are compared without letter case, accepted by @developer after the `TASK-016` audit (`docs/sync/017`)
* 2026-12-22 | todo | @claude — Shared placeholder function, which adds the dependency on `TASK-017`, and reserved identifier `ground`, decided by @developer in chat
