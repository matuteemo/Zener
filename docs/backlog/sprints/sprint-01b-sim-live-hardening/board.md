---
sprint: sprint-01b-sim-live-hardening
title: "MVP Sprint 01b — Live Simulation Hardening & Real-time Mode"
phase: mvp
status: done
start_date: 2026-12-22
end_date: 2026-12-23
updated: 2026-12-23
signed_by: "@claude"
---

# Sprint 01b — Live Simulation Hardening & Real-time Mode

## Sprint Goal
Implement the behavior that the `sim` spec requires and the spike did not deliver, so that the OpenSpec change `define-sim-module-spec` can be archived and `openspec/specs/sim/spec.md` frozen.

This is a corrective sprint between Sprint 01 and Sprint 02. It runs in parallel with [Sprint 02](../sprint-02-ui-first-slice/board.md) and does not block it.

## Scope Boundaries
* **In scope:**
  * Worker isolation from user init files, bounded live memory, channel selection, step limit after an input change and *Real-time* mode (groups 3 to 6 of `openspec/changes/archive/2026-12-23-define-sim-module-spec/tasks.md`).
  * Integration checks and archiving of the change (group 7), after the four tasks.
* **Out of scope:**
  * Qt 6 / `zener-ui`, the `zener-schematic` netlist compiler and `zener-library` descriptors (Sprint 02).
  * The `contracts` module, the `SimStream` IR and the `ISimulator` port.
  * Phase 2 and Phase 3 features.

## Dependency Order

```mermaid
flowchart TD
    T11["TASK-011: Init isolation"]
    T12["TASK-012: Memory & channels"]
    T13["TASK-013: Input step limit"]
    T14["TASK-014: Real-time mode"]
    F["Integration checks & archive"]

    T12 --> T14
    T13 --> T14
    T11 --> F
    T14 --> F
```

`TASK-011` goes first because it fixes a defect in the current worker.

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
* [TASK-011](../../tasks/sprint-01b-sim-live-hardening/TASK-011-worker-init-isolation.md) — Isolate the worker from user init files and leave no temporary directory | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-23, @claude)
* [TASK-012](../../tasks/sprint-01b-sim-live-hardening/TASK-012-live-memory-and-channel-selection.md) — Bound live memory and stream only the selected channels | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-23, @claude)
* [TASK-013](../../tasks/sprint-01b-sim-live-hardening/TASK-013-input-transition-step-limit.md) — Limit the timestep while an input change ramps | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-23, @claude)
* [TASK-014](../../tasks/sprint-01b-sim-live-hardening/TASK-014-real-time-mode.md) — Add the best-effort Real-time mode | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-23, @claude)

## Exit Criteria
* [x] All 4 tasks are `done` with suites passing under `headless` and `asan`; non-`ngspice` tests also under `tsan`
* [x] Cross-agent audits completed by `@antigravity`
* [x] Every requirement of the `sim` spec names at least one existing test (task 7.2 of the change)
* [x] `define-sim-module-spec` archived with `@developer` approval

## Status Log
* 2026-12-21 | draft | @claude — Created on @developer order after PR #19 was merged, as a corrective sprint parallel to Sprint 02
* 2026-12-23 | draft | @claude — The four tasks are `done` and `define-sim-module-spec` is archived, with @developer approval in chat
* 2026-12-23 | done | @claude — Sprint closed on @developer order, with its audit resolved (`docs/sync/024`) and PR #35, PR #36 and PR #37 merged
