---
id: TASK-002
title: "Define minimal sim_ipc stream sample types"
phase: mvp
sprint: sprint-01-spice-spike
module: sim
owner: claude
auditor: antigravity
status: todo
updated: 2026-12-05
signed_by: "@claude"
depends_on: ["TASK-001"]
openspec: null
created: 2026-12-05
---

# TASK-002 — Define minimal sim_ipc stream sample types

## Goal
Create the Qt-free `sim_ipc` sub-target inside `modules/sim/` with the minimal sample and run-status types streamed over shared memory during the spike. The `contracts` `SimStream` IR is deferred until schema codegen exists (`AGENTS.md` §3.3).

## Scope
* **In scope:**
  * `sim_ipc` CMake library sub-target.
  * Sample struct (`double` simulation timestamp, 32-bit channel id, `double` physical value) and status snapshot (`% real time`, running/paused/error state).
  * Validation helpers rejecting non-finite (`NaN`/`Inf`) sample payloads.
* **Out of scope:**
  * `modules/contracts`, JSON Schema codegen, ring buffer and control protocol (`TASK-009`).

## Target Files
* `modules/sim/CMakeLists.txt`
* `modules/sim/include/zener/sim/ipc/StreamSample.hpp`
* `modules/sim/src/ipc/StreamSample.cpp`
* `modules/sim/tests/StreamSampleTests.cpp`

## Test First
Write unit tests before implementing the types (`AGENTS.md` §4):
* Test file: `modules/sim/tests/StreamSampleTests.cpp` (`gtest`).
* Assertions: `static_assert(std::is_trivially_copyable_v<...>)` for shared-memory structs, `double` physical fields (`AGENTS.md` §3.9), and finite-value guards (`NaN`, `+Inf`, `-Inf`).
* Verification command: `cmake --build --preset headless && ctest --preset headless -R StreamSampleTests --output-on-failure`

## Acceptance Criteria
* [ ] `sim_ipc` compiles as pure C++20 with no Qt or `libngspice` dependency
* [ ] Shared-memory structures are trivially copyable and use `double` for physical quantities
* [ ] All `StreamSampleTests` pass under `headless` and `asan`

## Audit Checklist
* [ ] IPC types live only in `sim_ipc` (`AGENTS.md` §3.7)
* [ ] Public headers live under `modules/sim/include/zener/sim/ipc/` (`zener::sim::ipc`)
* [ ] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [ ] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-05 | todo | @antigravity — Drafted for Sprint 01 (pending @developer approval)
* 2026-12-05 | todo | @claude — Revised after developer-approved audit: types moved from contracts to sim_ipc
