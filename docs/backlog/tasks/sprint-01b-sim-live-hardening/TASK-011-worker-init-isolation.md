---
id: TASK-011
title: "Isolate the worker from user init files and leave no temporary directory"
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

# TASK-011 — Isolate the worker from user init files and leave no temporary directory

## Goal
Stop `zener-spice-worker` from running the user's `~/.spiceinit`, and remove its temporary directory as soon as ngspice has started (design D1, D2).

## Scope
* **In scope:**
  * A `.spiceinit` with one comment line in the temporary directory, written before `ngSpice_Init`. It must not be empty: ngspice then leaks 2 bytes and fails under `asan`.
  * Removal of the `setenv("HOME")` call, which protects nothing.
  * Removal of the temporary directory right after `ngSpice_Init`, in batch and live mode.
  * A preloaded test library that makes `getpwuid` return a test directory, built without sanitizers. The real home directory is never touched.
* **Out of scope:**
  * A kill during start-up, before the directory is removed.
  * Support for relative `.include` paths.

## Target Files
* `modules/sim/src/worker/RunWorker.cpp`
* `modules/sim/src/worker/IsolatedDirectory.hpp`
* `modules/sim/src/worker/SpiceWorkerEngine.cpp`
* `modules/sim/tests/WorkerIsolationTests.cpp`
* `modules/sim/tests/PasswordHomeOverride.cpp`
* `modules/sim/tests/WorkerProcess.hpp`
* `modules/sim/CMakeLists.txt`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. With a home directory whose `.spiceinit` contains `quit 3`, a batch run exits with code 0 and gives the right result.
  2. After the first live sample, `/proc/<pid>/cwd` of the worker points to a deleted directory. The test does not list `/tmp`, which would race with parallel tests.
* Verification command: `cmake --build --preset headless && ctest --preset headless -R "WorkerIsolationTests|WorkerDcDividerTests" --output-on-failure`

## Acceptance Criteria
* [x] The worker ignores `.spiceinit` in the home and in the working directory
* [x] A worker killed while it simulates leaves no temporary directory
* [x] Passes under `headless` and `asan`, with `verify_asan_link_order=0` only for the preloaded worker process

## Audit Checklist
* [x] Covers `Initialization isolation` and `No residue from a killed worker` of the `sim` spec
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] `libngspice` stays isolated in `sim_worker`, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-21 | todo | @claude — Created from group 2 of `openspec/changes/define-sim-module-spec/tasks.md`, on @developer order
* 2026-12-22 | in-progress | @claude — `@developer` approved in chat the change `define-sim-module-spec`, its tests and the edits of existing tests, and ordered the implementation in one pull request with one commit for each task
* 2026-12-22 | audit | @claude — Implemented on `feat/sim-live-hardening`: home `.spiceinit` ignored, directory deleted after start-up, 0 of 400 stopped runs left one
* 2026-12-23 | done | @claude — @developer approved the task in chat, after the @antigravity audit (`docs/sync/024`) passed its checklist. Its two start-up cases (`SLH-02`) were fixed in PR #36
