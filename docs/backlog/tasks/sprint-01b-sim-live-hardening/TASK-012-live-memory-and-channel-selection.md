---
id: TASK-012
title: "Bound live memory and stream only the selected channels"
phase: mvp
sprint: sprint-01b-sim-live-hardening
module: sim
owner: claude
auditor: antigravity
status: done
updated: 2026-12-23
signed_by: "@claude"
depends_on: ["TASK-008"]
openspec: "define-sim-module-spec"
created: 2026-12-21
---

# TASK-012 — Bound live memory and stream only the selected channels

## Goal
Make the worker enforce `.save none` in live mode and stream only the channels that the client selects, over protocol version 2 (design D3, D4, D9).

## Scope
* **In scope:**
  * `start` gains `channels` and `mode` (`accurate` or `real_time`), both required, and the protocol version becomes 2.
  * The worker inserts `.save none` after the title line in live mode only.
  * Channel filter in the worker: case-insensitive, repeated names merged, an empty list means every channel.
  * An unknown name is reported and the valid channels are streamed; a selection with no valid name ends in the error state. An empty name is rejected as an invalid message.
  * `SimClient` gains the mode and the channel list as trailing constructor parameters with defaults.
  * Until `TASK-014`, the worker ends a `real_time` run with an error.
* **Out of scope:**
  * The behavior of *Real-time* mode (`TASK-014`).
  * Changing the selection or the mode during a run.
  * Reading `.save` lines as a channel selection.

## Target Files
* `modules/sim/include/zener/sim/SimClient.hpp`
* `modules/sim/include/zener/sim/ipc/ControlProtocol.hpp`
* `modules/sim/include/zener/sim/ipc/ProtocolVersion.hpp`
* `modules/sim/src/client/SimClient.cpp`
* `modules/sim/src/ipc/ControlProtocol.cpp`
* `modules/sim/src/ipc/ControlValidation.hpp`
* `modules/sim/src/ipc/ControlValidation.cpp`
* `modules/sim/src/worker/LiveSession.hpp`
* `modules/sim/src/worker/LiveSession.cpp`
* `modules/sim/src/worker/SpiceWorkerEngine.hpp`
* `modules/sim/src/worker/SpiceWorkerEngine.cpp`
* `modules/sim/src/worker/RunWorker.cpp`
* `modules/sim/tests/ControlProtocolTests.cpp`
* `modules/sim/tests/LiveChannelTests.cpp`
* `modules/sim/tests/WallClockMeasurementTests.cpp`
* `modules/sim/CMakeLists.txt`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. `start` round-trips with both fields; a missing field, an unknown mode or an empty channel name is rejected.
  2. Selecting two channels of `heavy_load_ladder.cir` announces and streams only those two.
  3. The unknown, repeated and no-valid-name selections behave as in the scope.
  4. Worker memory stays bounded in a short run, with and without `.save` lines in the netlist.
  5. Label `measurement`: resident memory at 60 s of simulated time is within 10 % of its value at 10 s.
* Verification command: `cmake --build --preset headless && ctest --preset headless -R "ControlProtocolTests|ControlChannelTests|LiveChannelTests|SimIpcIntegrationTests|WallClock" --output-on-failure && ctest --test-dir build/headless -L measurement --output-on-failure`

## Acceptance Criteria
* [x] Memory of a live worker does not grow with simulated time, and batch runs keep every vector
* [x] Only selected channels reach the ring, and the error policy matches the spec
* [x] `@developer` approved the edit of the existing `ControlProtocolTests` literals, recorded in the status log
* [x] Passes under `headless` and `asan`; protocol tests also under `tsan`

## Audit Checklist
* [x] Covers `Bounded live memory`, `Channel selection` and `Protocol version` of the `sim` spec, and the protocol part of `Execution modes`
* [x] Existing `WallClock` suites still pass; any edit to them was approved by `@developer`
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] `libngspice` stays isolated in `sim_worker`, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-21 | todo | @claude — Created from group 3 of `openspec/changes/define-sim-module-spec/tasks.md`, on @developer order
* 2026-12-22 | in-progress | @claude — `@developer` approved in chat the change `define-sim-module-spec`, its tests and the edits of existing tests, and ordered the implementation in one pull request with one commit for each task
* 2026-12-22 | audit | @claude — Implemented on `feat/sim-live-hardening`: memory at 11.8 MB from 10 s to 60 s; protocol version 2; `@developer` authorized the edits of `ControlProtocolTests` and `WallClockMeasurementTests`
* 2026-12-23 | done | @claude — @developer approved the task in chat, after the @antigravity audit (`docs/sync/024`) passed its checklist.
