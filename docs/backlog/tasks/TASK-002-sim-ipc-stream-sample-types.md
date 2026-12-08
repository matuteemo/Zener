---
id: TASK-002
title: "Define minimal sim_ipc stream sample types"
phase: mvp
sprint: sprint-01-spice-spike
module: sim
owner: claude
auditor: antigravity
status: done
updated: 2026-12-08
signed_by: "@antigravity"
depends_on: ["TASK-001"]
openspec: null
created: 2026-12-05
---

# TASK-002 — Define minimal sim_ipc stream sample types

## Goal
Create the Qt-free `sim_ipc` sub-target inside `modules/sim/` with the minimal sample and run-status types streamed over shared memory during the spike. The `contracts` `SimStream` IR is deferred until schema codegen exists (`AGENTS.md` §3.3).

## Scope
* **In scope:**
  * `sim_ipc` CMake library sub-target, registered from the root `CMakeLists.txt` before `tests`.
  * `StreamSample`: `double simTimeSeconds`, `std::uint32_t channelId`, an explicit `std::uint32_t reserved`, and `double value`. 24 bytes, no implicit padding, every field default-initialized to zero. The unit of `value` is defined per channel by the channel table of `TASK-009`.
  * `RunState`: `enum class` over `std::uint32_t` with `Idle = 0`, `Running = 1`, `Paused = 2`, `Error = 3`, so a zeroed block never reports `Running`.
  * `RunStatus`: a by-value snapshot with `double percentRealTime`, `RunState state` and an explicit `std::uint32_t reserved`. 16 bytes, no implicit padding. `percentRealTime` is in percentage points: `100.0` is one times wall-clock time, matching `TASK-007`.
  * `isValid` helpers: a `StreamSample` needs finite `simTimeSeconds` and `value`; a `RunStatus` needs finite `percentRealTime` that is `>= 0` and a `state` within `Idle`..`Error`. `reserved` is never validated.
* **Out of scope:**
  * `modules/contracts`, JSON Schema codegen, ring buffer, run-status block layout and control protocol (`TASK-009`).

## Target Files
* `CMakeLists.txt`
* `modules/sim/CMakeLists.txt`
* `modules/sim/include/zener/sim/ipc/StreamSample.hpp`
* `modules/sim/src/ipc/StreamSample.cpp`
* `modules/sim/tests/StreamSampleTests.cpp`

## Test First
Write unit tests before implementing the types (`AGENTS.md` §4):
* Test file: `modules/sim/tests/StreamSampleTests.cpp` (`gtest`, suite named `StreamSampleTests`).
* Layout assertions, as `static_assert`: `sizeof` (24 and 16), `alignof` (8), every `offsetof` (`0`, `8`, `12`, `16` for the sample; `0`, `8`, `12` for the status), `sizeof` equal to the sum of the field sizes (no unnamed padding), `std::is_trivially_copyable_v`, `std::is_standard_layout_v`, `double` for the physical fields (`AGENTS.md` §3.9), and `std::uint32_t` as the underlying type of `RunState`. `std::has_unique_object_representations_v` is not asserted: it is `false` for any type holding a `double`.
* Value assertions: default construction yields all zeros and `RunState::Idle`; `isValid` rejects `NaN`, `+Inf` and `-Inf` in each `double` field, a negative `percentRealTime` (for example `-0.1`) and a `RunState` cast from an out-of-range integer; it accepts a non-zero `reserved`.
* Verification command: `cmake --build --preset headless && ctest --preset headless -R StreamSampleTests --output-on-failure`

## Acceptance Criteria
* [x] `sim_ipc` compiles as pure C++20 with no Qt or `libngspice` dependency
* [x] `StreamSample` and `RunStatus` are trivially copyable, standard-layout, free of implicit padding, and use `double` for physical quantities
* [x] All `StreamSampleTests` pass under `headless`, `asan` and `tsan`

## Audit Checklist
* [x] IPC types live only in `sim_ipc` (`AGENTS.md` §3.7)
* [x] Public headers live under `modules/sim/include/zener/sim/ipc/` (`zener::sim::ipc`)
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-05 | todo | @antigravity — Drafted for Sprint 01 (pending @developer approval)
* 2026-12-05 | todo | @claude — Revised after developer-approved audit: types moved from contracts to sim_ipc
* 2026-12-06 | todo | @claude — Revised after sync-005 audit: explicit padding, `RunState`/`RunStatus` snapshot, validation rules, `tsan` criterion, root `CMakeLists.txt`; file renamed from `TASK-002-contracts-sim-stream-types.md`
* 2026-12-06 | todo | @claude — `sim_ipc` has no `contracts` dependency in the spike; the edge of `docs/Proposal.md` §4.3 appears once the `SimStream` IR is generated (recorded in `TASK-008`)
* 2026-12-06 | in-progress | @claude — Tests written first and seen failing (header missing), then implemented
* 2026-12-06 | audit | @claude — `StreamSampleTests` (12) pass under `headless`, `asan`, `tsan`, `debug`, `release`; no Qt, `libngspice` or forbidden dependency; no code comments
* 2026-12-06 | audit | @antigravity — Audit checklist passed (IPC types isolated in sim_ipc, header/namespace under zener/sim/ipc, test-first verified via pre-impl spec 5232f50 + ext4 btime/mtime + 12/12 CTest across headless/asan/tsan/debug/release, zero code comments); ready for @developer approval to move to done
* 2026-12-08 | done | @antigravity — Approved by @developer
