---
sprint: sprint-02-ui-first-slice
title: "MVP Sprint 02 — First UI Slice"
phase: mvp
status: draft
start_date: null
end_date: null
updated: 2026-12-21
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
* **Out of scope:**
  * Full schematic editing, ERC, project files, instruments, the MCP server and the AppImage (later MVP sprints).
  * Channel selection, the step limit after an input change and *Real-time* mode, delivered by [Sprint 01b](../sprint-01b-sim-live-hardening/board.md).
  * Phase 2 and Phase 3 features.

## Ownership
* `@antigravity`: `zener-ui`, its layouts, themes and visual assets.
* `@claude`: `contracts`, `schematic`, `library`, `session`, CMake and the Qt build setup.

## Dependency Order

```mermaid
flowchart TD
    P["OpenSpec change & scope approval"]
    C["contracts"]
    S["schematic"]
    L["library"]
    E["session"]
    U["ui & apps/zener"]
    M["sim (exists)"]

    P --> C
    C --> S
    C --> L
    S --> E
    L --> E
    M --> E
    E --> U
```

`@antigravity` can design the window against the agreed `session` interface before `session` is finished.

## Before Starting
* [x] `@developer` confirms the scope
* [x] OpenSpec change `add-session-core` proposed and approved: it adds modules, schemas and the Qt 6 dependency (`AGENTS.md` §4, §6)
* [ ] OpenSpec change for `zener-ui` and `apps/zener` proposed by `@antigravity` and approved
* [ ] Task cards created from both changes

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
* *(empty)*

## Exit Criteria
* [ ] The user opens the application, starts the circuit, operates the switch and sees the LED respond to the simulation
* [ ] The `headless` preset still builds without Qt
* [ ] All sprint tasks are `done` with passing tests and cross-agent audit
* [ ] Developer approval recorded

## Status Log
* 2026-12-21 | draft | @claude — Sprint created on @developer order; scope confirmed, cards pending the OpenSpec change
* 2026-12-21 | draft | @claude — `proposal.md` of `add-session-core` explicitly approved by @developer in chat, with its dependencies and deviations, after the @antigravity review (`docs/sync/015`)
