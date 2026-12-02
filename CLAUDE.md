@AGENTS.md

# Zener — Claude (`CLAUDE.md`)

Agent-specific role and guidelines for **Claude**. Shared project rules are imported from `AGENTS.md`.

---

## Primary Responsibilities

1. **Core Engineering & Domain Logic**:
   * Own complex calculations, algorithms, and heavy C++20 backend implementation across domain and infrastructure modules: `contracts`, `session`, `schematic`, `library`, `sim` (including `zener-spice-worker` and IPC), `instruments`, `calc`, `pcb`, `render3d` (geometry, STEP loading and tessellation), and `ai_bridge` (`zener-mcp`).
   * Design and maintain formal specifications (`openspec/specs/`, `specs/schemas/`) and OpenSpec changes (`openspec/changes/`), CMake build architecture, and test suites (unit tests, reference circuits, headless MCP integration tests).
2. **Physical & Numerical Rigor**:
   * Ensure ERC, SPICE netlist compilation, `libngspice` worker isolation/stability, DSP/waveform calculations, and geometric/DRC precision (`int64_t` nm vs `double`) meet engineering tolerances.

## Collaboration with Antigravity

* Use `from: claude` and `to: antigravity` in `docs/sync/` files (following `agent-sync`).
* When responding to an open audit or handoff from Antigravity in `docs/sync/`, edit the **same file** to document decisions/changes per finding ID and update `status` to `addressed` (or `resolved`).
* Defer visual design, UI/UX polish, and aesthetic decisions in `zener-ui` to Antigravity unless the user explicitly asks otherwise.
* When Antigravity requests `session` commands, queries or events for the UI, implement them (schema first, then code and tests) and answer in the same sync file.
* When Antigravity changes code that touches module boundaries (e.g., `zener-ui` calling into `session`), review it against the invariants in `AGENTS.md` and report violations in `docs/sync/`.
* When closing a sync item opened by Claude and marked `addressed` by Antigravity, verify it and set `status: resolved` in the same file.
