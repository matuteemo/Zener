---
id: TASK-016
title: "Define the shared formats and generate their C++ code"
phase: mvp
sprint: sprint-02-ui-first-slice
module: contracts
owner: claude
auditor: antigravity
status: done
updated: 2026-12-22
signed_by: "@claude"
depends_on: []
openspec: "add-session-core"
created: 2026-12-21
---

# TASK-016 — Define the shared formats and generate their C++ code

## Goal
Create `contracts` from three JSON Schemas, with a generator that writes the C++ structs and their serialization at build time (design D1 to D4, D7).

## Scope
* **In scope:**
  * Draft-07 schemas for commands, circuits and component descriptors.
  * `tools/generate_contracts.py`, with the Python standard library only. It stops with an error on any schema keyword that it does not support.
  * The ports `IComponentResolver` and `ISimulator`.
  * `json-schema-validator` 2.4.0, linked only by tests.
* **Out of scope:**
  * Generated MCP tools and the `SimStream` format.
  * Checks that need the whole circuit, such as repeated references (`TASK-018`).

## Target Files
* `specs/schemas/commands.json`
* `specs/schemas/circuit.json`
* `specs/schemas/component.json`
* `tools/generate_contracts.py`
* `modules/contracts/`
* `CMakeLists.txt`
* `vcpkg.json`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. Every command, a circuit and a descriptor serialize to JSON that the independent validator accepts, and read back as equal values.
  2. The coordinate 9007199254740993 survives a round trip.
  3. A missing field, an unknown field, a fractional coordinate, an unknown command and a rotation of 45 or 360 are rejected, and the error names the culprit.
  4. The generator fails on a schema with an unsupported keyword, and on two definitions with the same name that differ.
  5. An identifier that is not a UUID and a coordinate that does not fit in `int64_t` are rejected, and the error names the field.
  6. A value that the schema forbids, such as NaN, is not written.
  7. A list of commands is read in order, and is rejected if one of them is invalid.
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless -R "Contracts" --output-on-failure`

## Acceptance Criteria
* [x] `@developer` approved the schemas and the tests, recorded in the status log
* [x] Changing a schema regenerates the code in the next build, and generated files are not in Git
* [x] Passes under `headless`, `asan` and `tsan`

## Audit Checklist
* [x] Covers the `contracts` spec, except `Identity comes from the command`, whose replay is tested in `TASK-018`
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] Module encapsulation holds, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-21 | todo | @claude — Created from group 3 of `openspec/changes/add-session-core/tasks.md`, on @developer order
* 2026-12-22 | in-progress | @claude — Started on @developer order. @developer accepted in chat four additions to the design (D2): one struct per repeated definition, UUID format, range of integers and no invalid values on write; and the interface over JSON text
* 2026-12-22 | in-progress | @claude — The three schemas are valid Draft-07. The 47 new `headless` tests build and fail against stubs, and the other tests pass. Waiting for @developer to approve the schemas and the tests
* 2026-12-22 | in-progress | @claude — @developer explicitly approved the three schemas and the tests in chat
* 2026-12-22 | in-progress | @claude — Generator, `contracts` and the two ports implemented, with the approved tests untouched. All pass: `headless` (240), `asan` (236), `tsan` (171), `debug` (242) and `release` (242). A field added to `circuit.json` appeared in the next build, and generated files stay in `build/`
* 2026-12-22 | audit | @claude — Handed to @antigravity for audit on @developer order
* 2026-12-22 | audit | @antigravity — Audit passed with no defects; the five presets were run again with the same results (`docs/sync/017`)
* 2026-12-22 | done | @claude — Explicitly approved by @developer in chat
