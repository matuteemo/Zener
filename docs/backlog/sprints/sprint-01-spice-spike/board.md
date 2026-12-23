---
sprint: sprint-01-spice-spike
title: "MVP Sprint 01 — SPICE Worker Technical Spike & Reference Circuits"
phase: mvp
status: done
start_date: 2026-12-05
end_date: 2026-12-21
updated: 2026-12-23
signed_by: "@claude"
---

# Sprint 01 — SPICE Worker Technical Spike & Reference Circuits

## Sprint Goal
Execute the mandatory Phase 1 simulation spike (`docs/Proposal.md` §3 `zener-sim`, §8) using isolated `zener-spice-worker` processes and `libngspice` over raw SPICE netlists in `tests/reference_circuits/`: validate numerical accuracy, hot interactive external sources, `sim_ipc` shared-memory streaming, and wall-clock pacing so `openspec/specs/sim/spec.md` can be frozen on empirical data.

## Scope Boundaries
* **In scope:**
  * Headless C++20 CMake + `vcpkg` bootstrap (`gtest`, `nlohmann-json`), system `libngspice`, minimal `sim_ipc` stream types, isolated `zener-spice-worker`, `sim_ipc`, interactive external sources (`GetVSRCData`/`GetISRCData`), wall-clock pacing (*Accurate* `% real time` + *Real-time* mode spike), MVP analog reference circuits, and the `sim` OpenSpec proposal.
* **Pre-spec spike (approved by `@developer`, 2026-12-05):** `TASK-001` goes through its own OpenSpec change. `TASK-002`–`TASK-007` and `TASK-009` run before `openspec/specs/sim/spec.md` exists, so their tests trace to `docs/Proposal.md`; `TASK-008` ratifies them. The code is the production base.
* **Out of scope:**
  * Qt 6 / `zener-ui`, `zener-schematic` netlist compiler, `zener-library` JSON descriptors (deferred to Sprint 02).
  * Phase 2 features: batch `.dc`/`.ac` sweeps, Bode/FFT UI, XSPICE digital/mixed-signal simulation.
  * Phase 3 modules: `pcb` (`ZENER_ENABLE_PCB=OFF`) and `render3d` (`ZENER_ENABLE_RENDER3D=OFF`).

## Dependency Order

```mermaid
flowchart TD
    T1["TASK-001: Headless CMake & vcpkg"]
    T2["TASK-002: sim_ipc stream types"]
    T3["TASK-003: Worker lifecycle & DC divider"]
    T4["TASK-004: RC charge & LED rectifier"]
    T5["TASK-005: Interactive external sources"]
    T6["TASK-006: SimClient & worker wiring"]
    T7["TASK-007: Wall-clock pacing & op-amp"]
    T8["TASK-008: Spike report & sim OpenSpec"]
    T9["TASK-009: sim_ipc ring buffer & protocol"]
    T10["TASK-010: ngspice overlay port"]

    T1 --> T2
    T1 --> T3
    T2 --> T9
    T9 --> T6
    T3 --> T4
    T1 --> T10
    T10 --> T5
    T4 --> T5
    T5 --> T6
    T6 --> T7
    T4 --> T8
    T5 --> T8
    T6 --> T8
    T7 --> T8
```

## Kanban Board

### Todo
* *(empty)*

### In Progress
* *(empty)*

### Audit
* *(empty)*

### Blocked
* *(empty)*

### Done
* [TASK-001](../../tasks/sprint-01-spice-spike/TASK-001-headless-cmake-vcpkg.md) — Bootstrap headless CMake build, presets, vcpkg manifest and system libngspice | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-06, @claude)
* [TASK-002](../../tasks/sprint-01-spice-spike/TASK-002-sim-ipc-stream-sample-types.md) — Define minimal sim_ipc stream sample types | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-08, @antigravity)
* [TASK-003](../../tasks/sprint-01-spice-spike/TASK-003-spice-worker-dc-divider.md) — Isolate libngspice in zener-spice-worker and simulate a DC voltage divider | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-08, @antigravity)
* [TASK-004](../../tasks/sprint-01-spice-spike/TASK-004-reference-circuits-rc-and-rectifier.md) — Validate transient accuracy on RC step charge and half-wave diode-LED rectifier | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-10, @antigravity)
* [TASK-005](../../tasks/sprint-01-spice-spike/TASK-005-interactive-external-sources.md) — Implement hot interactive inputs via ngspice external sources (GetVSRCData / GetISRCData) | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-14, @antigravity)
* [TASK-010](../../tasks/sprint-01-spice-spike/TASK-010-ngspice-overlay-port.md) — Build libngspice 45.2 from source through a vcpkg overlay port with the external-source leak patched | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-14, @antigravity)
* [TASK-009](../../tasks/sprint-01-spice-spike/TASK-009-sim-ipc-ring-buffer-and-protocol.md) — Build the sim_ipc ring buffer and JSON control protocol | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-19, @claude)
* [TASK-006](../../tasks/sprint-01-spice-spike/TASK-006-sim-client-supervisor.md) — Build the SimClient supervisor and connect it to the worker over sim_ipc | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-21, @claude)
* [TASK-007](../../tasks/sprint-01-spice-spike/TASK-007-wall-clock-pacing-and-realtime-mode.md) — Validate wall-clock pacing (% real time) and Real-time mode on an op-amp circuit | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-21, @claude)
* [TASK-008](../../tasks/sprint-01-spice-spike/TASK-008-spike-report-and-sim-openspec.md) — Document SPICE spike findings and propose openspec/specs/sim/spec.md | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-21, @claude)

## Exit Criteria
* [x] All 10 tasks reach `done` with GTest suites passing under `headless` and `asan`; non-`ngspice` tests also under `tsan`
* [x] Cross-agent audits completed by `@antigravity`
* [x] Spike report and `openspec/changes/define-sim-module-spec/` approved by `@developer`

## Status Log
* 2026-12-05 | draft | @antigravity — Sprint 01 drafted (pending @developer approval)
* 2026-12-05 | draft | @claude — Revised after developer-approved audit; TASK-009 added
* 2026-12-23 | done | @claude — Sprint closed on @developer order. Its ten tasks have been `done` since 2026-12-21, with their audits resolved (`docs/sync/004` to `docs/sync/007` and `docs/sync/009` to `docs/sync/014`). The last audited run passes 189 tests under `headless` and `asan`, and 124 under `tsan`
