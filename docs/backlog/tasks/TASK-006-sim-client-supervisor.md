---
id: TASK-006
title: "Build the SimClient supervisor and connect it to the worker over sim_ipc"
phase: mvp
sprint: sprint-01-spice-spike
module: sim
owner: claude
auditor: antigravity
status: done
updated: 2026-12-21
signed_by: "@claude"
depends_on: ["TASK-005", "TASK-009"]
openspec: null
created: 2026-12-05
---

# TASK-006 — Build the SimClient supervisor and connect it to the worker over sim_ipc

## Goal
Add the in-process supervisor client in `modules/sim` that launches and monitors `zener-spice-worker`, and wire the worker to the `sim_ipc` ring buffer and control channel of `TASK-009`.

## Scope
* **In scope:**
  * `SimClient`: creates the shared memory with `memfd_create` and a socket pair, passes both descriptors to the child, supervises it.
  * The memfd is created with `MFD_CLOEXEC | MFD_ALLOW_SEALING` and sealed with `F_SEAL_SHRINK | F_SEAL_GROW | F_SEAL_SEAL` right after `ShmRingBuffer::create`, so the worker cannot resize it and crash the client with `SIGBUS`.
  * `SimClient` validates every popped `StreamSample` with `ipc::isValid` and discards the invalid ones, because `ShmRingBuffer::pop` returns raw samples.
  * Control-channel transport in `sim_ipc` (`ControlChannel`): an `AF_UNIX` `SOCK_STREAM` socket pair carrying each encoded `ControlMessage` behind a 4-byte length prefix, with a maximum frame size of 16 MiB. Both endpoints use it; neither `SimClient` nor the worker frames messages itself (`AGENTS.md` §3.7).
  * Worker-side handling of `start`, `pause`, `resume`, `set_input`, `stop`, and error reporting.
  * Worker IPC mode: `zener-spice-worker --ipc <shmFd> <controlFd>`. The netlist arrives as the lines of the `start` message, and `set_input` replaces the JSON input schedule of batch mode, which stays unchanged.
  * `pause` blocks inside the ngspice `SendData` callback on a condition variable; `resume` and `stop` wake it. No `bg_halt`.
  * When the `.tran` ends on its own, the worker publishes `RunState::Idle` and waits for `stop`, then exits with code `0`. `RunState` gains no new value.
  * Worker-side `SendInitData` (channel table) and `SendData` callbacks that push `StreamSample` entries into the ring buffer during the run.
  * End-to-end lifecycle and crash-isolation integration tests.
* **Out of scope:**
  * `zener-session` integration, Qt UI consumer, Windows IPC adapters (Phase 4).

## Target Files
* `modules/sim/CMakeLists.txt`
* `modules/sim/include/zener/sim/ipc/ControlChannel.hpp`
* `modules/sim/src/ipc/ControlChannel.cpp`
* `modules/sim/include/zener/sim/SimClient.hpp`
* `modules/sim/src/client/SimClient.cpp`
* `modules/sim/src/worker/SpiceWorkerEngine.hpp`
* `modules/sim/src/worker/SpiceWorkerEngine.cpp`
* `modules/sim/src/worker/LiveSession.hpp`
* `modules/sim/src/worker/LiveSession.cpp`
* `modules/sim/src/worker/InputSchedule.hpp`
* `modules/sim/src/worker/InputSchedule.cpp`
* `modules/sim/src/worker/RunWorker.cpp`
* `modules/sim/tests/ControlChannelTests.cpp`
* `modules/sim/tests/SimIpcIntegrationTests.cpp`

## Test First
Write integration tests before implementing the client (`AGENTS.md` §4):
* Test files: `modules/sim/tests/ControlChannelTests.cpp` and `modules/sim/tests/SimIpcIntegrationTests.cpp` (`gtest`).
* `ControlChannelTests` (no `libngspice`, so it also runs under `tsan`):
  1. Every message round-trips over a socket pair, including a netlist larger than the default `SO_SNDBUF`.
  2. A frame header above 16 MiB, a truncated frame, and a closed peer are reported as errors, never as a message.
* `SimIpcIntegrationTests` assertions:
  1. `start` → client reads live samples → `set_input` changes the waveform → `pause` stops sample emission → `resume` restarts it → `stop` ends the worker with exit code `0`.
  2. `SIGKILL` of the worker mid-run leaves `SimClient` in an error state, without crashing, with no new entry in `/dev/shm` and no leaked descriptor.
  3. The shared-memory descriptor the client hands to the worker cannot be resized: `ftruncate` on it fails.
* Verification command: `cmake --build --preset headless && ctest --preset headless -R "ControlChannelTests|SimIpcIntegrationTests" --output-on-failure`

## Acceptance Criteria
* [x] Client receives live samples over shared memory and drives inputs with `set_input`
* [x] `pause` and `resume` stop and restart sample emission
* [x] The shared memory is sealed against resizing, and invalid samples never reach the client's consumer
* [x] Killing the worker mid-run is isolated with no client crash and no leaked shared memory
* [x] Passes under `headless` and `asan` (label `ngspice`, so not run under `tsan`)

## Audit Checklist
* [x] IPC protocol and control-channel framing live **only** in `sim_ipc` (`AGENTS.md` §3.7)
* [x] The `sim` client target never links `libngspice` or `sim_worker`
* [x] Strictly Qt-free (`AGENTS.md` §3.4) and zero code comments (`AGENTS.md` §4)
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)

## Status Log
* 2026-12-05 | todo | @antigravity — Drafted for Sprint 01 (pending @developer approval)
* 2026-12-05 | todo | @claude — Revised after developer-approved audit: ring buffer and protocol split into TASK-009
* 2026-12-06 | todo | @claude — File renamed from `TASK-006-sim-ipc-ring-buffer-and-control.md` to match the title (sync-005 `SIM-04`)
* 2026-12-19 | todo | @claude — Scope gains `resume`, sample validation, memfd sealing and the `sim_ipc` length-prefixed `SOCK_STREAM` control channel, from the `TASK-009` audit (`docs/sync/011`) as chosen by @developer
* 2026-12-19 | todo | @claude — Scope records the @developer decisions of 2026-12-18: `--ipc` worker mode with the netlist in `start`, `pause` blocking in `SendData`, and `Idle` until `stop` at the natural end of a run
* 2026-12-21 | in-progress | @claude — Started without an OpenSpec change on @developer order; both test suites written and red, waiting for @developer test approval
* 2026-12-21 | audit | @claude — @developer approved the tests; implementation passes `headless` 168/168, `asan` 168/168 and `tsan` 110/110, tests unchanged since approval
* 2026-12-21 | done | @claude — Audit passed with no defects (`docs/sync/012` resolved, @antigravity); @developer approved the task
