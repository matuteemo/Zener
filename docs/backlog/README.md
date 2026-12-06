# Zener Backlog & Sprint Workflow

Git-native Kanban tracking for **Zener**. Every task is tiny, well-scoped, testable, and auditable, stored in Markdown inside `docs/backlog/` and tracked in Git.

---

## Directory Layout

```text
docs/backlog/
├── README.md                          # Workflow rules, statuses, and Definition of Done
├── templates/
│   ├── task.md                        # Atomic task card template
│   └── sprint.md                      # Sprint goal and Kanban board template
├── tasks/
│   └── TASK-NNN-<short-slug>.md       # Immutable task cards (files never move)
└── sprints/
    └── sprint-NN-<short-slug>/
        └── board.md                   # Sprint goal, scope boundaries, and status columns
```

* **Stable task paths:** Task files live permanently in `docs/backlog/tasks/TASK-NNN-<short-slug>.md`. Never move task files across folders or renumber IDs—links, Git commits, and audit history stay intact.
* **Product backlog:** Unscheduled tasks have `sprint: null` and `status: backlog`.

---

## Status Columns

| Status | Meaning | Who sets it |
| :--- | :--- | :--- |
| `backlog` | Unscheduled item in the product backlog (`sprint: null`) | `@antigravity`, `@claude`, `@developer` |
| `todo` | Scheduled in an active or drafted sprint, ready to start | `@antigravity`, `@claude`, `@developer` |
| `in-progress` | Actively being implemented by the task `owner` | Task `owner` (`@claude` or `@antigravity`) |
| `audit` | Tests pass; ready for cross-agent audit and developer review | Task `owner` |
| `blocked` | Waiting on a dependency, decision, or `docs/sync/` resolution | Any agent or `@developer` |
| `done` | Cross-agent audit passed and explicitly approved by the developer | `@developer` (or agent after explicit approval) |

---

## Mandatory Date & Signature Rule

Every status change MUST record the **status**, **date** (`YYYY-MM-DD`), and **signature** (`@claude`, `@antigravity`, or `@developer`) in three places:

1. **Task YAML frontmatter:** update `status`, `updated`, and `signed_by`.
2. **Task `## Status Log`:** append a new line:
   ```markdown
   - YYYY-MM-DD | <status> | @<signature> — <short reason or evidence>
   ```
3. **Sprint `board.md`:** move the card bullet to the matching column and update its `(YYYY-MM-DD, @signature)` tag.

---

## Obsidian Compatibility

YAML frontmatter keys (`id`, `status`, `sprint`, `phase`, `module`, `owner`, `auditor`, `updated`, `signed_by`) map directly to Obsidian **Properties** and **Bases** (`group by: status`, filtered by `sprint`).

---

## Definition of Done

A task can move to `done` only when all of the following hold:

* **Test first (`AGENTS.md` §4):** Automated tests were written before implementation and were never weakened to pass.
* **Verification passes:** Relevant presets (`headless`, `asan`, `tsan`, etc.) build and pass tests cleanly.
* **Architecture invariants (`AGENTS.md` §3):** Qt-free core, process-isolated `libngspice`, strict module encapsulation, and zero code comments (`AGENTS.md` §4).
* **Cross-agent audit:** The `auditor` verified the `## Audit Checklist` and signed the transition.
* **Developer approval (`AGENTS.md` §6):** Explicitly approved by `@developer`.
