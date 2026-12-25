# Zener — Shared Agent Rules

Common rules for all AI agents working on **Zener** (open-source GPL-3.0-or-later, AI-native desktop EDA suite in C++20, Qt 6, and `libngspice`).
Primary architecture blueprint: `docs/Proposal.md`.

Agent-specific roles and instructions live in `GEMINI.md` (Antigravity) and `CLAUDE.md` (Claude). Rules that apply to both agents belong here; never duplicate them in the agent-specific files.

---

## 1. Ownership & Collaboration

The two agents are complementary: each owns its area, and every boundary crossing is coordinated through `docs/sync/`.

| Area | Owner | Other agent's role |
| :--- | :--- | :--- |
| Domain & infrastructure modules: `contracts`, `session`, `schematic`, `library`, `sim` (+ `sim_ipc`, `zener-spice-worker`), `instruments`, `calc`, `pcb`, `render3d` | **Claude** | Antigravity audits |
| `ai_bridge` / `zener-mcp` (base and intent tools) | **Claude** | Antigravity audits tool ergonomics |
| `openspec/config.yaml`, `specs/schemas/`, CMake, `vcpkg.json`, `tools/`, CI, cross-module test suites (`tests/`) | **Claude** | Antigravity audits for gaps and consistency |
| `zener-ui` (layouts, themes, canvas visuals, panels, dialogs, UX flows) and `apps/zener` (entry point and wiring) | **Antigravity** | Claude provides the `session` commands, queries and events the UI needs, and reviews boundary compliance |
| `assets/` visual resources (icons, fonts, shaders for 2D look, themes) | **Antigravity** | — |
| Architecture, scope and quality audits | **Antigravity** | Claude responds and applies |
| `docs/Proposal.md` | Shared | Changes require user approval; record the rationale in `docs/sync/` |

* **OpenSpec is agent-neutral:** the ownership table applies to OpenSpec and tests too. Each agent writes the changes, module specs and tests for the areas it owns, and implements them itself.
* **Cross-boundary needs:** if a change requires work in the other agent's area (e.g., the UI needs a new query or event in `session`, or a domain change affects the UI), do not implement it yourself: open a `docs/sync/` note addressed to the owner, unless the user explicitly asks you to do it.
* **Product decisions** (scope, phases, UX direction, dependencies) belong to the user. Agents propose; the user decides.

---

## 2. Inter-Agent Synchronization (`docs/sync/`)

* Follow the `agent-sync` skill. It exists in two identical copies, `.agents/skills/agent-sync/SKILL.md` and `.claude/skills/agent-sync/SKILL.md`: **any edit must be applied to both**.
* Store all coordination notes in `docs/sync/` (gitignored, local only — **never** force-add or commit `docs/sync/`).
* Write `docs/sync/*.md` files in **English**, like every other project file.
* **Always respond in the same file**: update the `## Response and Resolution` section and change `status` (`open` → `addressed` → `resolved`) in the YAML frontmatter.

---

## 3. Architecture & Engineering Invariants

1. **Spec-Driven (SDD) + Object-Oriented (ODD)**: Formal specs are the source of truth, managed with **OpenSpec** (`openspec/`, `spec-driven` schema). Module specs live in `openspec/specs/<module>/spec.md`, mapped 1-to-1 to module folders without numeric prefixes; JSON Schemas live in `specs/schemas/`. Large changes go through an OpenSpec change in `openspec/changes/` (propose → apply → archive) using the `openspec-*` skills; small changes do not need one (§6). Keep specs and implementation aligned.
2. **Single Entry Point (`zener-session`)**: Every project mutation must go through `zener-session`'s `CommandBus` using deterministic, JSON-serializable commands on the shared `UndoStack`. Neither `zener-ui` nor `zener-mcp` may mutate domain modules directly.
3. **Schema-Generated Code**: C++ command/IR structs and MCP base tool definitions are generated from `specs/schemas/*.json` by `tools/`. Never edit generated code by hand; change the schema and regenerate. Conformance tests must validate serialized output against the schemas.
4. **Qt-Free Core**: The domain modules (`contracts`, `schematic`, `library`, `sim`, `instruments`, `calc`, `pcb`), `session`, `ai_bridge` and the `zener-mcp` and `zener-spice-worker` executables must remain strictly free of Qt dependencies. Qt is only allowed in `zener-ui` and the `apps/zener` wiring. Platform services are reached through ports (`ISessionTransport`, `IExecutor`, `ISimulator`, `IProjectStore`, `IPlotter`…).
5. **Decoupled Domain Modules**: `schematic` and `library` do not depend on each other; the netlist compiler resolves components through the `IComponentResolver` port defined in `contracts`. Respect the CMake dependency graph in `docs/Proposal.md` §4.3.
6. **Single-Writer Threading**: Commands are applied on one writer thread (the Qt main thread in `zener`, the session's own loop in headless `zener-mcp`). Heavy work (full ERC, netlisting, serialization, imports, DSP) runs off the writer thread on immutable snapshots and returns results as commands or events. Other threads never call into the model directly; they enqueue.
7. **Isolated Simulation**: `libngspice` runs exclusively inside isolated `zener-spice-worker` processes — never linked directly into `zener` or `zener-mcp`. The IPC protocol lives only in `sim_ipc`. Interactive inputs use ngspice external sources; `bg_halt`/`alter`/`bg_resume` are a fallback only.
8. **Shared AI Session Safety**: `zener-mcp` must never fall back to headless mode on a project locked by a running instance. Agent commands require user approval and are queued while the user has an interaction transaction open. Each MCP intent tool expands into base commands within a single transaction.
9. **Differentiated Numeric Precision**: Use `int64_t` in nanometers for geometric coordinates and `double` for physical quantities.
10. **Strict Module Encapsulation**:
    * Public API only in `modules/<name>/include/zener/<name>/` (namespaced `zener::<name>`).
    * Private implementation in `modules/<name>/src/`.
    * Unit tests in `modules/<name>/tests/`.
    * Never include another module's private headers or violate the CMake dependency graph.
11. **Thin Executables**: Keep `apps/zener`, `apps/zener-mcp`, and `apps/zener-spice-worker` as minimal entry points and wiring; all logic belongs in `modules/`.
12. **Optional Heavy Modules**: `pcb` and `render3d` stay behind the CMake options `ZENER_ENABLE_PCB` and `ZENER_ENABLE_RENDER3D`, **off by default until Phase 3**. Phases 1–2 code must not depend on them, nor pull in Clipper2, Boost.Geometry, OpenCASCADE or Assimp.

---

## 4. Scope, Dependencies & Quality

* **Phase discipline**: Implement only what belongs to the current phase in `docs/Proposal.md` §8. Anything from a later phase requires explicit user approval.
* **Dependencies**: Managed with **vcpkg in manifest mode**. Every new dependency goes into `vcpkg.json` with a pinned version, must be compatible with **GNU GPLv3**, and needs user approval.
* **Build presets**: Use the presets in `CMakePresets.json` (`debug`, `release`, `headless`, `asan`, `tsan`). The `headless` preset must always build without Qt.
* **Test first**: Write the test before the code. Every functional change must include or update unit tests (and reference circuits / headless MCP tests when applicable) tracing back to the requirements and scenarios in `openspec/specs/`.
* **Only critical tests**: Never write tests for the sake of writing them. Write only the most critical ones.
* **Unit test rules**: every agent writes and reviews C++ unit tests following `docs/build/2026-12-08_build_test-rules.md`. Read it before touching tests.
* **Test approval before code**: for every functional change (features and bug fixes), write the tests first and stop until the developer approves them. Approval in the agent's chat is enough; a `docs/sync/` note or another agent cannot grant it. Before approval, only the tests and the minimal declarations, empty stubs and CMake wiring they need to build may be written. Docs, config and refactors without behavior changes are exempt.
* **Tests are not negotiable**: It is forbidden to modify a test to make the code pass. If a test seems wrong, stop, explain why to the developer and change it only with explicit approval.
* **No code comments**: Do not write comments in code. Code must explain itself through clear naming, small functions and module structure.
* **Modular code**: Keep code files small and single-purpose; split into modules instead of growing large files.

---

## 5. Language & Communication

* **Language**: Code, identifiers, specs, commit messages, and public documentation are written in **English**. This applies to every agent and every file, including `docs/sync/` and OpenSpec artifacts. Only the conversation with the user follows the user's language (Spanish).
* **Product identity**: Describe Zener on its own terms. Do not frame it as a clone of, or as based on, any existing commercial EDA tool, and do not mention such tools as references in docs, specs or code.

---

## 6. Documents, Naming & Approval

* **Developer approval**: Nothing is final without explicit developer approval: documents, specs, architecture and code changes.
* **Change workflow** (same for every agent):
  * **Large changes** require OpenSpec. Before implementing, create an OpenSpec change (`openspec-propose`): its `proposal.md` is the change document (what and why). Wait for approval before applying it (`openspec-apply-change`). Large means new features, schema changes, new dependencies and changes of similar weight.
  * **Small changes** (such as bug fixes, internal refactors, docs or config tweaks) need no OpenSpec change: a well-written commit is enough (imperative subject, body explaining what and why).
  * If unsure which one applies, ask the developer.
* **Branch and PR per change**: every change (large or small) is made on its own new branch created from `develop`, never directly on `develop` or `main`. When the changes are done, open a pull request targeting `develop`.
* **No assumptions**: If something is unclear, ambiguous, out of scope, or contradicts `docs/Proposal.md` / `openspec/specs/`, ask the developer or log it in `docs/sync/`. Never fill gaps with assumptions.
* **Short documents**: No document may exceed **500 lines**. If more is needed, split it into new documents inside `docs/` or `openspec/` and link them by reference.
* **Naming standard** (new documentation only): every new document is named `YYYY-MM-DD_<category>_<short-description>.md` (e.g. `2026-12-02_ui-ux_simulation-toolbar.md`) and lives in `docs/<category>/`. Categories:
  * `ui-ux`: UI/UX design and `zener-ui` implementation.
  * `back`: core and domain modules.
  * `sim`: simulation (`sim`, `sim_ipc`, `zener-spice-worker`).
  * `ai`: MCP and `ai_bridge`.
  * `arch`: architecture.
  * `build`: CMake, CI and dependencies.
* **Document header**: every new document starts with YAML frontmatter: `category`, `date`, `author` (`claude` | `antigravity`), `summary` (one line) and `status` (`draft` | `approved`).
* **Exceptions**: existing documents (e.g. `docs/Proposal.md`) keep their current names, `docs/sync/` keeps its own `NNN-topic.md` format defined by the `agent-sync` skill, `docs/backlog/` keeps its own task and sprint format defined in `docs/backlog/README.md`, and `openspec/` keeps the layout and file names defined by OpenSpec.
* **Diagrams**: every diagram created in `openspec/` must be made in mermaid code and must be vertical.
