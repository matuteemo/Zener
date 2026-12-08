---
id: TASK-003
title: "Isolate libngspice in zener-spice-worker and simulate a DC voltage divider"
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

# TASK-003 — Isolate libngspice in zener-spice-worker and simulate a DC voltage divider

## Goal
Create the thin `apps/zener-spice-worker` executable backed by a `libngspice` worker engine in the `sim_worker` target of `modules/sim` that loads a SPICE netlist, executes operating-point / transient runs in an isolated child process, captures errors cleanly, and validates accuracy on a DC voltage divider.

## Scope
* **In scope:**
  * `sim_worker` CMake sub-target inside `modules/sim/`, the only target that links `libngspice`, linked only by `apps/zener-spice-worker`. Its public header includes no ngspice header.
  * Worker runner wrapping `ngSpice_Init`, output and `ControlledExit` callbacks, netlist loading, and teardown; thin `main.cpp`.
  * Batch CLI: `zener-spice-worker --netlist <file> --output <file.csv>`. CSV with a header row (`time` plus vector names) and 17 significant digits. Exit code `0` on success; non-zero with a message on stderr otherwise.
  * Reference netlist `tests/reference_circuits/dc_voltage_divider.cir` ($V_{\text{in}} = 10\,\text{V}$, $R_1 = R_2 = 1\,\text{k}\Omega$).
* **Out of scope:**
  * Shared-memory IPC (`TASK-009`, `TASK-006`), interactive external sources (`TASK-005`), schematic-to-netlist compilation.

## Decisions
Approved by `@developer` (2026-12-06, `docs/sync/006-task-003-spice-worker-audit.md`); `TASK-008` folds them into the `sim` spec.
* **CSV:** `time` is always the first column and appears once; `.op` emits one row with `time = 0`. Other columns keep ngspice names and order. Numbers use `std::to_chars` with 17 significant digits.
* **Failure:** non-zero exit on an ngspice `stderr` line starting with `Error:`, `Error on line`, `Fatal error:` or `Internal Error:`, or containing `simulation(s) aborted`, `cannot recover` or `ignored!`; on any `ControlledExit` (without calling `run` when it fires while loading); and on a plot without data. Other warnings are forwarded to `stderr` with exit `0`.
* **Analyses:** exactly one plot besides `const`, named `op*` or `tran*`.
* **Init isolation:** `--netlist` and `--output` are resolved to absolute paths, then `chdir` and `HOME` point to an empty directory before `ngSpice_Init`. The `spinit` warning line is dropped. `ngSpice_nospinit` and `ngSpice_nospiceinit` are not used (they crash).
* **LSan:** measure whether `leak:libngspice` hides a deliberate temporary leak in a Zener callback; if it does, propose a narrower suppression to `@developer`.

## Implementation Results
* **Known limitation:** because of the init isolation, a relative `.include`/`.lib` path fails with a diagnostic; absolute paths work.
* **LSan (`DEF-01`):** `leak:libngspice` hides leaks in Zener callbacks (10 deliberate allocations, all suppressed). Without suppressions, successful runs report no leaks; only failing runs report allocations made inside `libngspice`, and all tests still pass. `@developer` approved removing the suppression (2026-12-08): `cmake/lsan.supp` and its `asan` preset entry are deleted.

## Target Files
* `apps/zener-spice-worker/CMakeLists.txt`
* `apps/zener-spice-worker/main.cpp`
* `modules/sim/CMakeLists.txt`
* `modules/sim/worker/include/zener/sim_worker/RunWorker.hpp`
* `modules/sim/src/worker/RunWorker.cpp`
* `modules/sim/src/worker/SpiceWorkerEngine.hpp`
* `modules/sim/src/worker/SpiceWorkerEngine.cpp`
* `modules/sim/tests/WorkerDcDividerTests.cpp`
* `tests/reference_circuits/dc_voltage_divider.cir`

## Test First
Write the test before implementing the worker runner (`AGENTS.md` §4):
* Test file: `modules/sim/tests/WorkerDcDividerTests.cpp` (`gtest`).
* Assertions:
  1. Launching `zener-spice-worker` on `dc_voltage_divider.cir` yields $V_{\text{out}} = 5.0\,\text{V} \pm 10^{-6}\,\text{V}$ and exit code `0`.
  2. Launching `zener-spice-worker` on a malformed netlist (unknown device type or syntax error) returns a non-zero exit code with a non-empty captured error message and no crash.
* Verification command: `cmake --build --preset headless && ctest --preset headless -R WorkerDcDividerTests --output-on-failure`

## Acceptance Criteria
* [x] `dc_voltage_divider.cir` matches analytical $V_{\text{out}} = 5.0\,\text{V}$ within $\pm 10^{-6}\,\text{V}$
* [x] Invalid netlists produce a clean non-zero exit with captured diagnostic output
* [x] An ngspice controlled exit ends the worker with a non-zero code and a diagnostic
* [x] Every ngspice test drives the child process; no test binary links `libngspice`
* [x] Tests pass under both `headless` and `asan` presets

## Audit Checklist
* [x] `libngspice` is linked **only** into `sim_worker` and the worker executable, never into client or test binaries (`AGENTS.md` §3.7)
* [x] `apps/zener-spice-worker/main.cpp` contains only entry-point wiring (`AGENTS.md` §3.11)
* [x] Strictly Qt-free (`AGENTS.md` §3.4) and zero code comments (`AGENTS.md` §4)
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] Scope of `cmake/lsan.supp` measured: `leak:libngspice` also hides leaks whose stack passes through `libngspice` into Zener callbacks (`docs/sync/004-task-001-build-bootstrap-audit.md` `DEF-01`)

## Status Log
* 2026-12-05 | todo | @antigravity — Drafted for Sprint 01 (pending @developer approval)
* 2026-12-05 | todo | @claude — Revised after developer-approved audit: sim_worker isolation and CLI contract
* 2026-12-08 | in-progress | @claude — Implementation ordered by @developer on branch feat/task-003-spice-worker
* 2026-12-08 | audit | @claude — 17 worker tests pass; full suite passes under headless, asan, tsan (ngspice excluded), debug and release
* 2026-12-08 | audit | @claude — Removed the libngspice leak suppression, approved by @developer
* 2026-12-08 | audit | @antigravity — Audit checklist passed (libngspice linked only into sim_worker and zener-spice-worker verified via ldd, thin 6-line main.cpp, Qt-free caches and zero code comments, test-first verified via ext4 btime/mtime + 36/36 CTest across headless/asan/debug/release and 19/19 tsan, LSan callback scope measured and lsan.supp removed per Q-06); ready for @developer approval to move to done
* 2026-12-08 | done | @antigravity — Approved by @developer
