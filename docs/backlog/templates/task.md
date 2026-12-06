---
id: TASK-000
title: "Short imperative task title"
phase: mvp
sprint: null
module: sim
owner: claude
auditor: antigravity
status: backlog
updated: 2026-12-05
signed_by: "@antigravity"
depends_on: []
openspec: null
created: 2026-12-05
---

# TASK-000 — Short imperative task title

## Goal
One or two sentences describing the single, atomic deliverable of this task.

## Scope
* **In scope:**
  * Concrete deliverable item.
* **Out of scope:**
  * Explicitly excluded work or later-phase features.

## Target Files
* `path/to/file`

## Test First
Write the test before implementation (`AGENTS.md` §4):
* Test file: `path/to/TestFile.cpp`
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless --output-on-failure`

## Acceptance Criteria
* [ ] Criterion 1 (objective and verifiable)
* [ ] Criterion 2

## Audit Checklist
* [ ] Respects `docs/Proposal.md` phase scope and module dependency graph
* [ ] Core modules remain Qt-free and encapsulated (`AGENTS.md` §3)
* [ ] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [ ] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-05 | backlog | @antigravity — Created from template
