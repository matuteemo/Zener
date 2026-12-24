---
sprint: sprint-05-real-component-limits
title: "MVP Sprint 05 — Real Component Limits"
phase: mvp
status: active
start_date: 2026-12-24
end_date: null
updated: 2026-12-24
signed_by: "@claude"
---

# Sprint 05 — Real Component Limits

## Sprint Goal
Bring the simulated parts closer to real ones, and warn the user when a circuit exceeds the absolute maximum of a part.

## Scope Boundaries
* **In scope:**
  * The OpenSpec change `add-real-component-limits`, in a single card.
* **Out of scope:**
  * What its `proposal.md` leaves out. The solver tolerances are a small fix on their own branch, which goes before group 3 of its `tasks.md`.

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
* [TASK-026](../../tasks/sprint-05-real-component-limits/TASK-026-real-component-limits.md) — Add real component limits and overload warnings | owner: `claude`, then `antigravity` | status: `done` (2026-12-24, @claude)

## Exit Criteria
* [ ] All sprint tasks are `done` with passing tests and cross-agent audit
* [ ] Developer approval recorded

## Status Log
* 2026-12-24 | active | @claude — Sprint created on `@developer` approval of `add-real-component-limits`
* 2026-12-24 | active | @claude — `TASK-026` done on `@developer` order: PR #54 merged and `add-real-component-limits` archived. The circuits by hand and the audit of `docs/sync/030` are still open, so the sprint stays active
