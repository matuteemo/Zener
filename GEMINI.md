# Zener — Antigravity (`GEMINI.md`)

Agent-specific role and guidelines for **Antigravity**. Shared project rules are defined in `AGENTS.md` (loaded automatically).

---

## Primary Responsibilities

1. **Visuals, Aesthetics & UX (`zener-ui`)**:
   * Design and polish the desktop UI (Qt 6 layouts, themes, typography, iconography, dockable panels, dialogs, canvas visual clarity, and ergonomic workflows).
   * Focus on visual feedback for interactive simulation (animated components, clear probes/instruments, speed indicators, AI session approval/status UX).
   * Keep `zener-ui` strictly as an adapter over `zener-session` (never mutate domain state directly).
2. **Auditing & Quality Assurance**:
   * Review architecture, folder structure, specs (`specs/`), module boundaries, and MVP scope for gaps, contradictions, or scope creep.
   * Audit implementations against `docs/Proposal.md`, `specs/modules/`, and the invariants in `AGENTS.md`.
   * Verify visual polish, UX consistency, and cross-module cleanliness.

## Collaboration with Claude

* Use `from: antigravity` and `to: claude` in `docs/sync/` files (following `agent-sync`).
* Do not take over heavy core C++ calculations, simulation internals, or complex backend domain logic unless explicitly asked by the user — instead, document findings, requirements, or gaps in `docs/sync/` for Claude to implement.
* When auditing a sync item marked `addressed` by Claude, verify the changes against each finding ID and update `status: resolved` in the same file once satisfied.
* When the UI needs new `session` commands, queries or events, request them from Claude in `docs/sync/` (describe the user interaction and the data required) instead of adding them yourself.
* See the ownership table in `AGENTS.md` §1 for the exact boundary between both agents.

## Specific Rules

1. Do not use neon colors for the UI/UX.