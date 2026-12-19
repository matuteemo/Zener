---
id: TASK-009
title: "Build the sim_ipc ring buffer and JSON control protocol"
phase: mvp
sprint: sprint-01-spice-spike
module: sim
owner: claude
auditor: antigravity
status: done
updated: 2026-12-19
signed_by: "@claude"
depends_on: ["TASK-002"]
openspec: null
created: 2026-12-05
---

# TASK-009 — Build the sim_ipc ring buffer and JSON control protocol

## Goal
Implement, without `libngspice`, the SPSC shared-memory ring buffer and the JSON control messages used between `SimClient` and `zener-spice-worker`.

## Scope
* **In scope:**
  * Lock-free SPSC ring over a mapped file descriptor. The producer never blocks: when full it drops the new sample and increments a drop counter.
  * Protocol version in the shared-memory header and in the first control message; a mismatch is an error.
  * Run-status block in the shared-memory header, written by the worker and read by the client without the socket. It holds independent lock-free atomics (`std::atomic<double>` for `percentRealTime`, `std::atomic<std::uint32_t>` for the `RunState` value), because `std::atomic<RunStatus>` is not lock-free and plain concurrent access is a data race. The reader builds a `RunStatus` snapshot and validates it with the `TASK-002` helper. No seqlock unless the spike shows a tearing problem.
  * Messages: `start` (carries the netlist lines and the protocol version), `pause`, `resume`, `set_input`, `stop`, `error`, and a channel table (channel id to vector name) sent by the worker before the first sample.
  * JSON serialization with `nlohmann-json`, rejecting malformed or unknown messages.
* **Out of scope:**
  * Process launching and the worker wiring (`TASK-006`), Windows adapters (Phase 4).

## Target Files
* `modules/sim/CMakeLists.txt`
* `modules/sim/include/zener/sim/ipc/ProtocolVersion.hpp`
* `modules/sim/include/zener/sim/ipc/ShmRingBuffer.hpp`
* `modules/sim/include/zener/sim/ipc/ControlProtocol.hpp`
* `modules/sim/src/ipc/ShmRingBuffer.cpp`
* `modules/sim/src/ipc/ControlProtocol.cpp`
* `modules/sim/src/ipc/ControlValidation.hpp`
* `modules/sim/src/ipc/ControlValidation.cpp`
* `modules/sim/tests/ShmRingBufferTests.cpp`
* `modules/sim/tests/ControlProtocolTests.cpp`

## Test First
Write unit tests before implementing (`AGENTS.md` §4):
* Ring: FIFO order across wrap-around, drop count when full, concurrent producer/consumer with no torn sample, version mismatch rejected.
* Status block: a concurrent writer and reader exchange `RunStatus` snapshots under `tsan`, and a snapshot with a non-finite or negative `percentRealTime` or an out-of-range state is rejected.
* Protocol: round-trip of every message; malformed, unknown, and non-finite inputs rejected.
* Verification command: `cmake --build --preset headless && ctest --preset headless -R "ShmRingBufferTests|ControlProtocolTests" --output-on-failure`

## Acceptance Criteria
* [x] All tests pass under `headless`, `asan`, and `tsan`
* [x] `sim_ipc` has no `libngspice` or Qt dependency

## Audit Checklist
* [x] Public headers under `modules/sim/include/zener/sim/ipc/`
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-05 | todo | @claude — Split from TASK-006 after developer-approved audit
* 2026-12-06 | todo | @claude — Scope gains the run-status block of lock-free atomics (sync-005 `SIM-02`)
* 2026-12-19 | in-progress | @claude — Started without OpenSpec on @developer order, tests first; @developer added `resume` and placed the protocol version only in `start`
* 2026-12-19 | in-progress | @claude — @developer approved the `ShmRingBufferTests` and `ControlProtocolTests` suites in chat
* 2026-12-19 | audit | @claude — Ring buffer and control protocol implemented; `headless` 129/129, `asan` 129/129, `tsan` 88/88 (62/62 new tests in each); the five tests that passed against the stubs were seen failing under targeted mutations of `decode`, `pop` and `readStatus`, with @developer approval; waiting for @antigravity audit and @developer approval
* 2026-12-19 | done | @claude — Audit passed with no defects (`docs/sync/011` resolved, @antigravity); @developer approved PR #16
