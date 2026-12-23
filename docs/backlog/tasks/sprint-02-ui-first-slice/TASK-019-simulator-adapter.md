---
id: TASK-019
title: "Adapt SimClient to the ISimulator port"
phase: mvp
sprint: sprint-02-ui-first-slice
module: sim
owner: claude
auditor: antigravity
status: done
updated: 2026-12-22
signed_by: "@claude"
depends_on: ["TASK-016"]
openspec: "add-session-core"
created: 2026-12-21
---

# TASK-019 — Adapt SimClient to the ISimulator port

## Goal
Let `session` control a live run through `ISimulator`, without knowing `SimClient` (design D7, D9).

## Scope
* **In scope:**
  * `SpiceSimulator`: start, pause, resume, stop, set input, advance, and the latest value of a channel by name in any letter case.
  * `latestCurrent(source)` in `ISimulator` and in the adapter, which adds the `#branch` suffix of ngspice.
  * The state that was requested is reported at once. A failure of the client always wins.
  * Stop waits 100 ms at most, before the client is destroyed, and always ends as stopped with an empty error. The destructor calls it.
  * A run that reaches the end of its `.tran` is reported as stopped.
  * If the worker cannot be launched, start throws `std::system_error` and keeps the previous state.
  * `workerPid()`, outside `ISimulator`, for the tests of this card and of `TASK-020`.
* **Out of scope:**
  * Changes to the worker, the protocol or the behavior of `SimClient`.
  * Channel selection and *Real-time* mode (Sprint 01b).

## Target Files
* `modules/contracts/include/zener/contracts/ISimulator.hpp`
* `modules/sim/include/zener/sim/SpiceSimulator.hpp`
* `modules/sim/src/client/SpiceSimulator.cpp`
* `modules/sim/tests/SpiceSimulatorTests.cpp`
* `modules/sim/CMakeLists.txt`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. Start, pause, resume, stop and a new start give the expected states against the real worker.
  2. Right after a pause, without advancing, the state is paused and the speed is 0.
  3. An input change reaches the latest value of a channel.
  4. A killed worker gives the failed state with an error.
  5. Stopping a suspended worker returns within 250 ms as stopped with an empty error, and the process no longer exists.
  6. A start after a failure runs and clears the error.
  7. A short run that ends by itself gives the stopped state.
  8. A worker executable that does not exist makes start throw, and the state does not change.
  9. The latest current of a source is found by its netlist name in any letter case.
  10. Destroying the simulator with a suspended worker takes less than 250 ms, and the process no longer exists.
  11. Destroying the simulator with a healthy worker ends it without a line in `stderr`.
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless -R "SpiceSimulatorTests" --output-on-failure`

## Acceptance Criteria
* [x] `sim` links `contracts`; `sim_ipc` and the worker do not
* [x] The existing `sim` suites pass without changes
* [x] Passes under `headless` and `asan`

## Audit Checklist
* [x] Covers the simulator side of `Simulation control`, `Failure of the simulator` and `Responsive session` of the `session` spec
* [x] No conflict with the cards of Sprint 01b that change `SimClient`
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] Module encapsulation holds, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-21 | todo | @claude — Created from group 6 of `openspec/changes/add-session-core/tasks.md`, on @developer order
* 2026-12-22 | todo | @claude — Launch failure, natural end, error after stop and `workerPid()` decided by @developer in chat; scope and assertions updated
* 2026-12-22 | in-progress | @claude — `latestCurrent` added to `ISimulator`, decided by @developer in chat. 18 tests written on @developer order; all fail against the stubs in `headless`. Waiting for @developer to approve them
* 2026-12-22 | in-progress | @claude — @developer approved the 18 tests in chat and ordered the implementation
* 2026-12-22 | audit | @claude — The 18 tests pass under `headless` and `asan`, unchanged since the approval, also when repeated 30 and 10 times. Full suites pass: `headless` 423, `asan` 419, `tsan` 332. `WallClockTimingTests.HeavyLoadReportsItsSlowMotion` failed once while two suites ran in parallel and passed alone
* 2026-12-22 | audit | @claude — `LatestCurrentFindsTheSourceInAnyLetterCase` compares both readings with `EXPECT_NEAR` instead of `EXPECT_EQ` (test rules §3), authorized by @developer in chat
* 2026-12-22 | audit | @claude — @antigravity audit passed with no defects (`docs/sync/021`). It recommended that the destructor calls `stop()`; @developer ordered it in this task
* 2026-12-22 | audit | @claude — 2 destructor tests written on @developer order and seen failing, approved in chat together with the implementation. Full suites pass: `headless` 425, `asan` 421, `tsan` 332, `debug` and `release` 520 each
* 2026-12-22 | done | @claude — @antigravity audit passed with no defects and verified the destructor (`docs/sync/021`, resolved); approved by @developer in chat
