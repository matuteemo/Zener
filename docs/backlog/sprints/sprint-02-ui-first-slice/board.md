---
sprint: sprint-02-ui-first-slice
title: "MVP Sprint 02 — First UI Slice"
phase: mvp
status: done
start_date: 2026-12-21
end_date: 2026-12-23
updated: 2026-12-23
signed_by: "@claude"
---

# Sprint 02 — First UI Slice

## Sprint Goal
Put the interface on screen, connected to a real simulation: a Qt window shows a small circuit, runs it, and reacts when the user operates it. This tests the path from `ui` through `session` to `sim` for the first time.

## Scope Boundaries
Scope confirmed by `@developer` (2026-12-21).

* **In scope:**
  * `zener-ui` and `apps/zener`: main window, schematic canvas, *Play / Pause / Stop*, speed indicator, one switch and one animated LED.
  * `session`: the commands, queries and events that this window needs.
  * `contracts`, `schematic` and `library`: the minimum to describe that circuit, compile its netlist and resolve its components.
  * A first canvas to place components and draw wires by hand (`TASK-021`), added by `@developer` on 2026-12-22.
  * Moving, deleting and editing elements (`TASK-022`), added by `@developer` on 2026-12-22.
  * Running a drawn circuit with one graph (`TASK-023`), added by `@developer` on 2026-12-22.
* **Out of scope:**
  * *Undo/Redo*, ERC, project files, instruments, the MCP server and the AppImage (later MVP sprints).
  * Channel selection, the step limit after an input change and *Real-time* mode, delivered by [Sprint 01b](../sprint-01b-sim-live-hardening/board.md).
  * Phase 2 and Phase 3 features.

## Ownership
* `@antigravity`: `zener-ui`, its layouts, themes and visual assets, except the first canvas of `TASK-021` and `TASK-022`.
* `@claude`: `contracts`, `schematic`, `library`, `session`, CMake and the Qt build setup.

## Dependency Order

```mermaid
flowchart TD
    T15["TASK-015: Qt build"]
    T16["TASK-016: contracts & generator"]
    T17["TASK-017: library"]
    T18["TASK-018: schematic & netlist"]
    T19["TASK-019: simulator adapter"]
    T20["TASK-020: session & sample circuit"]
    T21["TASK-021: wiring window"]
    T22["TASK-022: circuit editing"]
    T23["TASK-023: simulation graph"]
    U["zener-ui (change by @antigravity)"]
    A["apps/zener wiring"]

    T16 --> T17
    T16 --> T18
    T16 --> T19
    T17 --> T18
    T17 --> T20
    T18 --> T20
    T19 --> T20
    T15 --> T21
    T18 --> T21
    T21 --> T22
    T22 --> U
    T22 --> T20
    T20 --> T23
    T22 --> T23
    T15 --> U
    T16 --> U
    T20 --> A
    U --> A
```

`TASK-015` goes first because it holds the main risk of the sprint. `TASK-016` does not depend on it.

`@antigravity` can design the window against the agreed `session` interface before `session` is finished.

## Before Starting
* [x] `@developer` confirms the scope
* [x] OpenSpec change `add-session-core` proposed and approved: it adds modules, schemas and the Qt 6 dependency (`AGENTS.md` §4, §6)
* [x] OpenSpec change for `zener-ui` and `apps/zener` proposed by `@antigravity` and approved: `add-simulation-graph`
* [x] Task cards of `add-session-core` created: `TASK-015` to `TASK-021`
* [x] Task cards of the UI change created: `TASK-023`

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
* [TASK-015](../../tasks/sprint-02-ui-first-slice/TASK-015-qt-build.md) — Build Qt 6 through vcpkg for the UI presets | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-22, @claude)
* [TASK-016](../../tasks/sprint-02-ui-first-slice/TASK-016-contracts-and-generator.md) — Define the shared formats and generate their C++ code | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-22, @claude)
* [TASK-017](../../tasks/sprint-02-ui-first-slice/TASK-017-component-library.md) — Load the component library from descriptors | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-22, @claude)
* [TASK-018](../../tasks/sprint-02-ui-first-slice/TASK-018-schematic-and-netlist.md) — Model the circuit and compile its netlist | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-22, @claude)
* [TASK-019](../../tasks/sprint-02-ui-first-slice/TASK-019-simulator-adapter.md) — Adapt SimClient to the ISimulator port | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-22, @claude)
* [TASK-020](../../tasks/sprint-02-ui-first-slice/TASK-020-session.md) — Build the session and the sample circuit | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-22, @claude)
* [TASK-021](../../tasks/sprint-02-ui-first-slice/TASK-021-wiring-window.md) — Draw components and wires by hand in a Qt window | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-22, @claude)
* [TASK-022](../../tasks/sprint-02-ui-first-slice/TASK-022-circuit-editing.md) — Move, delete and edit the elements of a circuit | owner: `claude` | auditor: `antigravity` | status: `done` (2026-12-22, @claude)
* [TASK-023](../../tasks/sprint-02-ui-first-slice/TASK-023-simulation-graph.md) — Run the drawn circuit and plot its signals | owner: `claude` | auditor: none, waived by `@developer` | status: `done` (2026-12-23, @claude)

## Exit Criteria
* [x] The user opens the application, starts the circuit, operates the switch and sees the LED respond to the simulation
* [x] The `headless` preset still builds without Qt
* [x] All sprint tasks are `done` with passing tests and cross-agent audit, except the audit of `TASK-023`, waived by `@developer`
* [x] Developer approval recorded

## Status Log
* 2026-12-21 | draft | @claude — Sprint created on @developer order; scope confirmed, cards pending the OpenSpec change
* 2026-12-21 | draft | @claude — `proposal.md` of `add-session-core` explicitly approved by @developer in chat, with its dependencies and deviations, after the @antigravity review (`docs/sync/015`)
* 2026-12-21 | draft | @claude — `TASK-015` to `TASK-020` created on @developer order after PR #21 was merged
* 2026-12-22 | draft | @claude — `TASK-021` added on @developer order: the user can draw a circuit by hand after `TASK-018`
* 2026-12-22 | draft | @claude — `TASK-022` added on @developer order, with its own OpenSpec change `add-circuit-editing`
* 2026-12-22 | draft | @claude — `TASK-023` added on @developer order; its OpenSpec change is pending
* 2026-12-23 | draft | @antigravity — Proposed OpenSpec change `add-simulation-graph` for `TASK-023` (`zener-ui` + `apps/zener`, `QPainter`) and replied to `docs/sync/020` requesting the `session` samples query from `@claude`; waiting for `@developer` approval
* 2026-12-23 | draft | @antigravity — Folded the backend part (`session`, `sim`, `schematic`, `library`, `contracts`) into `add-simulation-graph` so `@antigravity` owns the whole `TASK-023` (`@claude` audits); waiting for `@developer` approval
* 2026-12-23 | draft | @claude — `TASK-023` done: continued by `@claude` when `@antigravity` ran out of quota, tried and approved by `@developer`, who waived its cross-agent audit
* 2026-12-23 | done | @claude — Sprint closed on @developer order after PR #37 and PR #38 were merged. On the merged `develop`, `headless` (627 tests, without Qt) and `debug` (793 tests) pass
