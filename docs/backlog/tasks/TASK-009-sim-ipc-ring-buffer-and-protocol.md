---
id: TASK-009
title: "Build the sim_ipc ring buffer and JSON control protocol"
phase: mvp
sprint: sprint-01-spice-spike
module: sim
owner: claude
auditor: antigravity
status: todo
updated: 2026-12-05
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
  * Messages: `start`, `pause`, `set_input`, `stop`, `error`, and a channel table (channel id to vector name) sent by the worker before the first sample.
  * JSON serialization with `nlohmann-json`, rejecting malformed or unknown messages.
* **Out of scope:**
  * Process launching and the worker wiring (`TASK-006`), Windows adapters (Phase 4).

## Target Files
* `modules/sim/CMakeLists.txt`
* `modules/sim/include/zener/sim/ipc/ShmRingBuffer.hpp`
* `modules/sim/include/zener/sim/ipc/ControlProtocol.hpp`
* `modules/sim/src/ipc/ControlProtocol.cpp`
* `modules/sim/tests/ShmRingBufferTests.cpp`
* `modules/sim/tests/ControlProtocolTests.cpp`

## Test First
Write unit tests before implementing (`AGENTS.md` §4):
* Ring: FIFO order across wrap-around, drop count when full, concurrent producer/consumer with no torn sample, version mismatch rejected.
* Protocol: round-trip of every message; malformed, unknown, and non-finite inputs rejected.
* Verification command: `cmake --build --preset headless && ctest --preset headless -R "ShmRingBufferTests|ControlProtocolTests" --output-on-failure`

## Acceptance Criteria
* [ ] All tests pass under `headless`, `asan`, and `tsan`
* [ ] `sim_ipc` has no `libngspice` or Qt dependency

## Audit Checklist
* [ ] Public headers under `modules/sim/include/zener/sim/ipc/`
* [ ] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [ ] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-05 | todo | @claude — Split from TASK-006 after developer-approved audit
