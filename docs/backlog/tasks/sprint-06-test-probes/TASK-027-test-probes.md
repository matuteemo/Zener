---
id: TASK-027
title: "Add test probes for the oscilloscope and the multimeter"
phase: mvp
sprint: sprint-06-test-probes
module: session
owner: claude
auditor: antigravity
status: in-progress
updated: 2026-12-25
signed_by: "@claude"
depends_on: [TASK-025]
openspec: add-test-probes
created: 2026-12-25
---

# TASK-027 — Add test probes for the oscilloscope and the multimeter

## Goal
The user marks points of the circuit with labeled probes, and the instruments offer only what is connected by a wire or a probe.

## Scope
* **In scope:** the OpenSpec change `add-test-probes`, in `openspec/changes/add-test-probes/`. Groups 5 and 6 belong to `antigravity`.
* **Out of scope:** what its `proposal.md` leaves out.

## Target Files
* `specs/schemas/{circuit,commands}.json`
* `modules/{contracts,schematic,instruments,session,ui}/`

## Test First
* Test files: those of tasks 2.1, 3.1, 4.1, 5.1 and 6.1 of the change
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless --output-on-failure`

## Acceptance Criteria
* [ ] Every scenario of the change has a test that passes
* [ ] The five presets pass
* [ ] In the window of `zener`, both kinds of probe are read by the oscilloscope and the multimeter, also after they move during a run

## Audit Checklist
* [ ] Respects `docs/Proposal.md` phase scope and module dependency graph
* [ ] Core modules remain Qt-free and encapsulated (`AGENTS.md` §3)
* [ ] Tests written first and untouched to force a pass (`AGENTS.md` §4), with the exceptions that `@developer` approves in the log
* [ ] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-25 | in-progress | @claude — `@developer` approved the change in chat with the four points of its proposal, and ordered to start
* 2026-12-25 | in-progress | @claude — tests of task 2.1 written. Under `headless`, the 5 rejection cases failed as expected and the other 14 passed from the start, because the code that reads and writes the formats is generated from the schemas. `SampleFormats.hpp` changes its count of commands from 14 to 17. `debug` builds
* 2026-12-25 | in-progress | @claude — `@developer` approved the tests of task 2.1 in chat. Task 2.3 is implemented and all the tests of `contracts` pass
* 2026-12-25 | in-progress | @claude — tests of task 3.1 written, waiting for `@developer`. Under `headless`, the 35 new cases fail and the other 1277 pass, the 7 timing ones included. They fix two points that the spec leaves open: the 40 characters of a label are counted as letters and not as bytes, and a circuit whose last probe is deleted is equal to one that never had any
* 2026-12-25 | in-progress | @claude — `@developer` approved the tests of task 3.1 in chat with their two points, now in the spec of `schematic`. Tasks 3.3 to 3.5 are implemented and all the tests of `schematic` pass without changes
* 2026-12-25 | in-progress | @claude — tests of task 4.1 written, waiting for `@developer`. Under `headless`, the 23 new cases fail and the other 1312 pass, the 7 timing ones included. Every one of the 23 stops at the first probe command, because the stubs reject it. They fix one point that the spec leaves open: a rejected placement, movement or label of a probe has the code `invalid_probe`
* 2026-12-25 | in-progress | @claude — `@developer` approved the tests of task 4.1 in chat, with the code `invalid_probe`. Tasks 4.3 and 4.4 are implemented without changing any test. `headless` passes with 1335 tests, `asan` with 1307 and `tsan` with 1052. Groups 5 and 6 can start (`docs/sync/033`)
