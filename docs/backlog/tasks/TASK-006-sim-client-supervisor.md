---
id: TASK-006
title: "Build the SimClient supervisor and connect it to the worker over sim_ipc"
phase: mvp
sprint: sprint-01-spice-spike
module: sim
owner: claude
auditor: antigravity
status: todo
updated: 2026-12-05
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
  * Worker-side handling of `start`, `pause`, `set_input`, `stop`, and error reporting.
  * Worker-side `SendInitData` (channel table) and `SendData` callbacks that push `StreamSample` entries into the ring buffer during the run.
  * End-to-end lifecycle and crash-isolation integration tests.
* **Out of scope:**
  * `zener-session` integration, Qt UI consumer, Windows IPC adapters (Phase 4).

## Target Files
* `modules/sim/CMakeLists.txt`
* `modules/sim/include/zener/sim/SimClient.hpp`
* `modules/sim/src/client/SimClient.cpp`
* `modules/sim/src/worker/SpiceWorkerEngine.cpp`
* `apps/zener-spice-worker/main.cpp`
* `modules/sim/tests/SimIpcIntegrationTests.cpp`

## Test First
Write integration tests before implementing the client (`AGENTS.md` §4):
* Test file: `modules/sim/tests/SimIpcIntegrationTests.cpp` (`gtest`).
* Assertions:
  1. `start` → client reads live samples → `set_input` changes the waveform → `pause` stops sample emission → `stop` ends the worker with exit code `0`.
  2. `SIGKILL` of the worker mid-run leaves `SimClient` in an error state, without crashing, with no new entry in `/dev/shm` and no leaked descriptor.
* Verification command: `cmake --build --preset headless && ctest --preset headless -R SimIpcIntegrationTests --output-on-failure`

## Acceptance Criteria
* [ ] Client receives live samples over shared memory and drives inputs with `set_input`
* [ ] Killing the worker mid-run is isolated with no client crash and no leaked shared memory
* [ ] Passes under `headless` and `asan` (label `ngspice`, so not run under `tsan`)

## Audit Checklist
* [ ] IPC protocol lives **only** in `sim_ipc` (`AGENTS.md` §3.7)
* [ ] The `sim` client target never links `libngspice` or `sim_worker`
* [ ] Strictly Qt-free (`AGENTS.md` §3.4) and zero code comments (`AGENTS.md` §4)
* [ ] Tests written first and untouched to force a pass (`AGENTS.md` §4)

## Status Log
* 2026-12-05 | todo | @antigravity — Drafted for Sprint 01 (pending @developer approval)
* 2026-12-05 | todo | @claude — Revised after developer-approved audit: ring buffer and protocol split into TASK-009
* 2026-12-06 | todo | @claude — File renamed from `TASK-006-sim-ipc-ring-buffer-and-control.md` to match the title (sync-005 `SIM-04`)
