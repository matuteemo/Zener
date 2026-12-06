---
id: TASK-003
title: "Isolate libngspice in zener-spice-worker and simulate a DC voltage divider"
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

## Target Files
* `apps/zener-spice-worker/CMakeLists.txt`
* `apps/zener-spice-worker/main.cpp`
* `modules/sim/CMakeLists.txt`
* `modules/sim/worker/include/zener/sim_worker/RunWorker.hpp`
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
* [ ] `dc_voltage_divider.cir` matches analytical $V_{\text{out}} = 5.0\,\text{V}$ within $\pm 10^{-6}\,\text{V}$
* [ ] Invalid netlists produce a clean non-zero exit with captured diagnostic output
* [ ] An ngspice controlled exit ends the worker with a non-zero code and a diagnostic
* [ ] Every ngspice test drives the child process; no test binary links `libngspice`
* [ ] Tests pass under both `headless` and `asan` presets

## Audit Checklist
* [ ] `libngspice` is linked **only** into `sim_worker` and the worker executable, never into client or test binaries (`AGENTS.md` §3.7)
* [ ] `apps/zener-spice-worker/main.cpp` contains only entry-point wiring (`AGENTS.md` §3.11)
* [ ] Strictly Qt-free (`AGENTS.md` §3.4) and zero code comments (`AGENTS.md` §4)
* [ ] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [ ] Scope of `cmake/lsan.supp` measured: `leak:libngspice` also hides leaks whose stack passes through `libngspice` into Zener callbacks (`docs/sync/004-task-001-build-bootstrap-audit.md` `DEF-01`)

## Status Log
* 2026-12-05 | todo | @antigravity — Drafted for Sprint 01 (pending @developer approval)
* 2026-12-05 | todo | @claude — Revised after developer-approved audit: sim_worker isolation and CLI contract
