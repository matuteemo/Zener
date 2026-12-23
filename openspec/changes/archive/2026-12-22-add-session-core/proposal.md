# Proposal

## Why

Zener can simulate a circuit live, but nothing above `sim` exists, so there is no application to open. Sprint 02 puts the first window on screen, and `zener-ui` may only talk to `session`: this change builds the core that the window needs.

## What Changes

* **`contracts`:** the command, circuit and component formats, defined by JSON Schemas in `specs/schemas/`. A generator in `tools/` produces their C++ structs and JSON serialization at build time. The module also holds the `IComponentResolver` and `ISimulator` ports.
* **`library`:** loads component descriptors from JSON files. Five components: DC source, resistor, switch, LED and ground.
* **`schematic`:** the circuit model (components and wires), its connectivity and the SPICE netlist compiler.
* **`sim`:** an adapter that implements `ISimulator` on top of the existing `SimClient`. The worker and the protocol do not change.
* **`session`:** the single entry point. It executes commands, answers queries and publishes events.
* **Sample circuit:** a source, a switch, a resistor and an LED, stored as a list of commands that the application replays when it opens.
* **Wiring window:** a first Qt canvas to place components and draw wires by hand, in a program for manual tests (D14). `@developer` added it on 2026-12-22.
* **Qt build:** Qt 6 as an optional dependency of the `debug` and `release` presets, with a smoke test. `headless`, `asan` and `tsan` stay without Qt.

**Out of scope:**

* The rest of `zener-ui`, and `apps/zener`. `@antigravity` specifies and implements them in a separate change, against the `session` spec of this one.
* Moving or deleting elements, *Undo/Redo*, transactions, ERC and project files.
* The session server, MCP, agent approval and generated MCP tools.
* Potentiometers, push buttons, other components and symbol graphics.
* The expression language for visual behavior (see below).
* Channel selection, the step limit after an input change and *Real-time* mode (Sprint 01b).

**Deviations that this proposal asks to approve.** Each is limited to this slice:

1. **No `UndoStack` yet.** `AGENTS.md` §3.2 puts commands on it. Here the only edits load the circuit, so there is nothing for the user to undo. The wiring window (D14) adds elements without history and calls `schematic` without a session, because it is a program for manual tests. The sprint that adds editing adds the history and decides which commands enter it.
2. **Netlist compiled on the writer thread.** `AGENTS.md` §3.6 asks for a snapshot on another thread. This circuit has five components. The rule applies again when the user can edit circuits.
3. **LED brightness from a nominal current.** `docs/Proposal.md` §3 describes an expression. The descriptor holds the nominal current instead, and the expression language arrives with the components that need it.

`docs/Proposal.md` §4.3 also makes `sim_ipc` depend on `contracts`. That link still waits, as D8 of `define-sim-module-spec` decided.

## Capabilities

### New Capabilities

- `contracts`: the shared data formats of commands, circuits and components, and their validation.
- `library`: component descriptors and their resolution.
- `schematic`: circuit model, connectivity and netlist compilation.
- `session`: commands, queries and events, and the control of a live simulation.
- `ui`: the canvas to place components and draw wires. `@antigravity` extends it in the `zener-ui` change.

### Modified Capabilities

None. `sim` is being specified by `define-sim-module-spec`, and its behavior does not change here.

## Impact

* **Code:** new `modules/contracts`, `modules/library`, `modules/schematic`, `modules/session`, `modules/ui`, `specs/schemas/`, `tools/` and `assets/`; one new class in `modules/sim`; root CMake and presets. `AGENTS.md` §1 now assigns `apps/zener` to `@antigravity`, by `@developer` decision.
* **New dependencies, which need `@developer` approval:**

| Dependency | Version | License | Use |
| :--- | :--- | :--- | :--- |
| `qtbase` | 6.11.2 | GPLv3 / LGPLv3 | UI; only in a `ui` feature of the vcpkg manifest, which also brings the libraries of its features (D11) |
| `json-schema-validator` | 2.4.0 | MIT | Tests only: checks serialized output against the schemas |
| Python 3 | system, 3.10 or later | PSF | Build tool: runs the code generator, standard library only |

* **System packages:** Qt needs the development files of OpenGL, EGL, Wayland and xkbcommon, which are not installed on the development machine. Task 2.1 lists them and `@developer` installs them.
* **Build time:** the first `debug` or `release` configuration compiles Qt from source. The commit gate uses `headless` and is not affected.
* **Backlog:** `TASK-015` to `TASK-020` are created from this change after its approval. `TASK-021` was added on 2026-12-22 for the wiring window.
