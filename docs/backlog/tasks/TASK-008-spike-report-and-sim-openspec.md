---
id: TASK-008
title: "Document SPICE spike findings and propose openspec/specs/sim/spec.md"
phase: mvp
sprint: sprint-01-spice-spike
module: sim
owner: claude
auditor: antigravity
status: done
updated: 2026-12-21
signed_by: "@claude"
depends_on: ["TASK-004", "TASK-005", "TASK-006", "TASK-007"]
openspec: "define-sim-module-spec"
created: 2026-12-05
---

# TASK-008 — Document SPICE spike findings and propose openspec/specs/sim/spec.md

## Goal
Record empirical measurements from the SPICE worker spike in `docs/sim/` and create the formal OpenSpec change proposal (`openspec-propose`) to freeze `openspec/specs/sim/spec.md`, closing the mandatory spike gate in `docs/Proposal.md` §3 (`zener-sim`).

## Scope
* **In scope:**
  * Spike results report in `docs/sim/YYYY-MM-DD_sim_ngspice-spike-results.md` covering external-source convergence limits, `sim_ipc` throughput/latency, wall-clock pacing accuracy, continuous-run memory behavior and strategy, and the chosen *Real-time* mode mechanism.
  * The report records that a worker killed with `SIGKILL` leaves its empty `zener-spice-worker-*` temporary directory behind, and the change proposes how it is cleaned up.
  * OpenSpec change `openspec/changes/define-sim-module-spec/` (`proposal.md`, `design.md`, `specs/sim/spec.md`, `tasks.md`) tracing every requirement to automated tests. It ratifies the spike code as the production base, and its `tasks.md` references backlog TASK ids instead of duplicating them. It records that `sim_ipc` links `contracts` once the `SimStream` IR is generated (`docs/Proposal.md` §4.3) and is dependency-free until then.
  * Follow-ups from the `TASK-007` audit (`docs/sync/013`), to settle in the report and the change:
    * Memory: live mode enforces `.save none` in the worker, with a channel filter so large circuits do not fill the ring; batch mode keeps its vectors.
    * *Real-time* mode: `GetSyncData` step capping with `reltol=1e-2` is the recommended mechanism, defined as best effort that still paces and reports slow motion when saturated. The 60 us step gave 93 % to 99 % on 200 sections, so it does not reliably meet 95 %.
    * Abrupt `set_input`: a fixed 100 us maximum step crossed the 10 us ramp in a single step on resistive and RC circuits. The mode must reduce the step after an input change, with its own test, and the change bounds the interactive maximum step.
    * `SimClient` contract: `percentRealTime()` is refreshed by `poll()` and is 0 for the first 250 ms after start or resume; `droppedCount()` reads the ring directly.
* **Out of scope:**
  * Applying or archiving the OpenSpec change before `@developer` explicitly approves `proposal.md` (`AGENTS.md` §6).

## Target Files
* `docs/sim/YYYY-MM-DD_sim_ngspice-spike-results.md`
* `openspec/changes/define-sim-module-spec/proposal.md`
* `openspec/changes/define-sim-module-spec/design.md`
* `openspec/changes/define-sim-module-spec/specs/sim/spec.md`
* `openspec/changes/define-sim-module-spec/tasks.md`

## Test First
Verification before marking ready for `audit`:
* Verify every document is $\le 500$ lines (`AGENTS.md` §6).
* Verify `docs/sim/` report uses the required naming convention and YAML frontmatter (`category: sim`, `date`, `author: claude`, `summary`, `status: draft`).
* Verify every Mermaid diagram in `openspec/` is vertical (`flowchart TD`/`TB`, `AGENTS.md` §6).
* Verify 100% traceability between requirements in `specs/sim/spec.md` and automated GTest suites from `TASK-002`–`TASK-007` and `TASK-009`.

## Acceptance Criteria
* [x] Spike report documents concrete numbers for convergence, IPC throughput, `% real time` pacing, and *Real-time* mode trade-offs
* [x] OpenSpec proposal defines `sim` and `sim_ipc` contracts without leaving `Real-time` mode ambiguous
* [x] Every spec requirement maps to at least one automated test scenario

## Audit Checklist
* [x] Antigravity audits report and OpenSpec artifacts against `docs/Proposal.md` §3–§4 and `AGENTS.md` §3 invariants
* [x] All files written in English (`AGENTS.md` §5) with no commercial EDA tool references
* [x] Explicit `@developer` approval recorded before freezing `openspec/specs/sim/spec.md` (`AGENTS.md` §6)

## Status Log
* 2026-12-05 | todo | @antigravity — Drafted for Sprint 01 (pending @developer approval)
* 2026-12-05 | todo | @claude — Revised after developer-approved audit
* 2026-12-06 | todo | @claude — Scope records the deferred `sim_ipc` to `contracts` edge (sync-005 `SIM-05`)
* 2026-12-21 | todo | @claude — Scope gains the temporary directory left after `SIGKILL`, from the `TASK-006` audit (`docs/sync/012`), approved by @developer
* 2026-12-21 | todo | @claude — Scope gains the follow-ups of the `TASK-007` audit (`docs/sync/013`), approved by @developer
* 2026-12-21 | audit | @claude — Spike report and OpenSpec change `define-sim-module-spec` written on @developer order; `openspec validate --strict` passes. By @developer decision the change holds the complete spec, so requirements without code yet name the task that writes their tests (`TASK-011` to `TASK-014`); waiting for @antigravity audit and @developer approval
* 2026-12-21 | audit | @claude — @antigravity audit recommendations (`docs/sync/014`) approved by @developer and applied to the report and the change
* 2026-12-21 | audit | @claude — `proposal.md` of `define-sim-module-spec` explicitly approved by @developer in chat
* 2026-12-21 | done | @claude — Audit passed (`docs/sync/014` resolved, @antigravity); @developer approved the task, accepting that requirements without code are traced to the tests that `TASK-011` to `TASK-014` will write
