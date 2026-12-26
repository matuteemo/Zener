---
title: "Zener — Application Blueprint"
project: Zener
type: product-architecture
license: GPL-3.0-or-later
platform: Linux (Ubuntu) first · Windows/macOS later
language: English first
methodology: [SDD, ODD]
tags:
  - zener
  - eda
  - open-source
  - ai-native
  - cpp
  - qt
---

# Zener

> **Concept**
> **Zener** is an **open source (GPLv3 or later)** desktop EDA (*Electronic Design Automation*) suite. Its **graphical interface is the main product**, and it is built so that **AI agents can work in it natively (AI-native)**. A single visual environment covers schematic capture, **real-time interactive simulation** with animated components and virtual instruments, SPICE-accurate analysis, engineering calculations, PCB design, 3D visualization and manufacturing output.
> Any AI agent running in its provider's CLI (Claude Code, Codex, Antigravity, etc.) can open, edit and simulate the same project the user has on screen, **without the user needing an API key**.

---

## 1. Goals

* **First-class visual experience:** An intuitive desktop app: draw a circuit, press *Play* and watch it work. LEDs light up, motors spin and instruments measure.
* **Accessible, vendor-independent AI:** Any AI agent can drive the tool deterministically through an open protocol (**MCP**), using the CLI the user already has installed. No vendor lock-in and no API keys required.
* **Real physical reliability:** Avoid theoretical or hallucinated designs through automatic electrical rule checking (ERC), SPICE-based simulation and verification against real physical metrics.
* **Strict modularity:** Each engineering domain (schematic, library, simulation, instruments, calculations, PCB, 3D, UI, AI) lives in an independent module that can be analyzed, maintained and tested on its own, guided by **SDD** (*Spec-Driven Development*) and **ODD** (*Object-Oriented Design*).
* **Incremental delivery:** Build in parts, starting from a usable **Minimum Viable Product (MVP)** and growing it phase by phase.
* **Native performance:** GPU-accelerated desktop experience that scales from classroom circuits to complex multilayer boards.
* **Community growth:** Open codebase (GPLv3 or later), an open project format and compatibility with industry standards (SPICE models, KiCad symbols and footprints).

### 1.1 Target Users

Zener is for **everyone, starting with education**:

1. **Students and teachers** (MVP focus): ease of use, didactic components, visual simulation.
2. **Makers and hobbyists** (MVP focus): prototypes, from circuit to home-made or fabricated PCB.
3. **Professional engineers** (Phase 2 onward): precision analysis, vendor models, multilayer PCB and manufacturing.

---

## 2. How Zener Works

Zener is a **desktop application** built on an **engineering core that is decoupled from the UI**. That separation does not make the GUI secondary. It lets each engine be tested in isolation, and it lets the UI and AI agents work on exactly the same model.

The single entry point to that model is the **session** (`zener-session`): every change, whether it comes from the GUI or from an AI agent, enters as a **command** on one shared bus, with one history and shared *Undo/Redo*. Neither the UI nor the MCP server talks to the engines directly. The architecture is detailed in [Section 4](#4-architecture).

```mermaid
flowchart TB
    CLI["AI provider CLI<br/>(Claude Code · Codex · Antigravity)"]

    subgraph GUIProc["zener (GUI process)"]
        UI["zener-ui · Qt 6<br/><b>Main product</b>"]
        SRV["Session server<br/>(local socket)"]
        SES["zener-session<br/>CommandBus · UndoStack · EventBus · Query API"]
        subgraph Domain["Domain — pure C++20, no Qt"]
            SCH["schematic + ERC"]
            LIB["library"]
            SIMC["sim (client)"]
            INS["instruments"]
            CALC["calc"]
            PCB["pcb"]
            R3D["render3d"]
            CTR["contracts"]
        end
    end

    MCP["zener-mcp<br/>(stdio · relay or headless)"]
    W["zener-spice-worker × N<br/>(libngspice)"]

    CLI -- "MCP (stdio)" --> MCP
    MCP -- "JSON-RPC · same command schema" --> SRV
    UI -- "commands / queries" --> SES
    SES -- "events" --> UI
    SRV --> SES
    SES --> SCH & LIB & SIMC & INS & CALC & PCB
    UI -. "rendering only" .-> R3D
    SIMC -- "IPC: control + shared memory" --> W
    SCH & LIB & SIMC & INS & CALC & PCB & R3D --> CTR
```

### 2.1 Main Workflow (User in the GUI)

1. **Schematic capture:** The user drags components from the library onto the canvas, wires them and edits their values. **ERC** flags electrical problems in real time: missing `GND` reference, floating pins, shorts, invalid models.
2. **Interactive simulation (*Play / Pause / Stop*):** Pressing *Play* simulates the circuit live. The user flips switches, presses buttons and turns potentiometers while it runs, and sees the response immediately: LEDs whose brightness follows their current, displays, motors, relays, and virtual instruments (multimeter, oscilloscope, etc.) attached to the schematic.
3. **Batch precision analysis:** For rigorous measurements, classic SPICE analyses (`.op`, `.dc`, `.ac`, `.tran`) run and their results are shown as waveforms, Bode plots and FFT spectra.
4. **Metrics and calculations:** The calculation engine processes waveforms into objective results (RMS, ripple, dissipated power, rise time, frequency response) or sizes physical parameters.
5. **Transfer to PCB and synchronization (ECO):** The validated circuit moves to the physical domain while staying traceable through unique identifiers (UUIDs), so the schematic can be updated without losing the board layout.
6. **Physical verification, 3D and manufacturing:** Geometric design rules (**DRC**) are checked, the board is inspected in 3D with real component models, and standard manufacturing files are exported.

### 2.2 AI Agent Workflow (Shared Session)

The user opens Zener and, in their own terminal, runs their AI provider's CLI (Claude Code, Codex, Antigravity…) with Zener's MCP server configured. The agent connects to the **running instance** and works on the same project:

* **Connection approval:** When an agent connects, Zener asks *"Allow this agent to edit the project?"*. Nothing changes without that approval.
* Every agent action (place a component, wire, change a value, simulate) is a **command in the same history** the GUI uses. It **appears live on the canvas** and can be undone. Actions are **grouped per agent request** (one transaction), so a single *Undo* reverts a whole step.
* The UI shows when an agent is connected and marks its actions in the history.
* The agent receives objective results (ERC errors, simulation metrics) and iterates on real data, not assumptions.
* If no instance is open, the MCP server can run in **headless mode** directly on the project folder (automation, CI, tests).

```mermaid
sequenceDiagram
    actor User
    participant CLI as AI CLI (Claude Code / Codex / ...)
    participant MCP as zener-mcp (relay)
    participant SES as zener-session (GUI process)
    participant UI as zener-ui
    participant W as zener-spice-worker

    CLI->>MCP: connect (stdio)
    MCP->>SES: Session request (local socket)
    SES->>UI: Ask for approval
    UI-->>User: "Allow this agent to edit the project?"
    User->>UI: Allow
    User->>CLI: "Design a 5V regulator with an indicator LED"
    CLI->>MCP: add_component / connect / set_value
    MCP->>SES: Commands (one transaction)
    SES-->>UI: Domain events
    UI-->>User: Circuit appears live on the canvas
    CLI->>MCP: run_erc
    MCP->>SES: Query
    SES-->>MCP: ERC result
    CLI->>MCP: run_simulation
    MCP->>SES: Command
    SES->>W: CircuitIR (IPC)
    W-->>SES: WaveformDataset
    SES-->>MCP: Vout, ripple, power
    SES-->>UI: Results visible in the GUI
```

---

## 3. What the Application Includes (Modules & Capabilities)

### `zener-session` — Application Core (Single Entry Point)
* **CommandBus:** the only way to change the project. Commands are plain data, serializable to JSON, defined in `specs/schemas/commands.json`. The GUI and the MCP server send exactly the same commands.
* **Transactions:** group several commands into one *Undo* entry (an AI request, a mouse drag, a paste).
* **UndoStack:** a single history shared by the user and AI agents, with the origin of each entry (user / agent).
* **EventBus:** domain events (`ComponentAdded`, `NetsChanged`, `SimulationStarted`…) that the UI, incremental ERC and simulation react to.
* **Query API:** read-only access to the project state (used by the UI, MCP tools and tests).
* **Session server:** local socket speaking JSON-RPC with the command schema, behind an `ISessionTransport` port and implemented with **standalone Asio** (Unix domain sockets on Linux/macOS, AF_UNIX/named pipes on Windows in Phase 4). **No Qt dependency**, so `zener-mcp` stays Qt-free. It handles agent connection approval. It lives in this module, not in the UI, and the UI only shows the approval dialog.
* **Instance discovery:** each running instance publishes its socket at `$XDG_RUNTIME_DIR/zener/<pid>.sock` and registers the project path it has open. `zener-mcp` picks the instance by project path; if there is exactly one instance it uses it, otherwise it returns the list of open sessions so the agent can choose.
* **Project lock:** an open project holds a lockfile (`my_project.zener/.lock`, with the owner PID). `zener-mcp` **never falls back to headless** on a locked project held by a live process: it connects to that instance or fails with a clear error.
* **Remote command policy:** while the user has an interaction transaction open (dragging a wire, moving a selection, a modal dialog), agent commands are **queued** and applied when the transaction closes. The user can also pause the agent from the UI.
* **Command journal (Phase 2):** commands applied since the last save are appended to a journal, enabling autosave and crash recovery.

### `zener-ui` — Desktop Application (Main Product)
* Native **Qt 6** application (windows, menus, dialogs, dockable panels, shortcuts) with GPU-accelerated canvases.
* **Adapter only:** sends commands and queries to `zener-session` and reacts to its events. It never mutates the domain directly.
* **Renderer abstraction:** canvases draw through an internal rendering interface. The MVP schematic backend is **`QPainter` on a `QOpenGLWidget`** (GPU-accelerated, with text, antialiasing and curves handled by Qt). A custom **OpenGL 3.3+** or **QRhi** (Vulkan/Metal/Direct3D) backend is reserved for the PCB editor and the 3D viewer, without touching the editors. The spatial index (R-tree) is shared by the schematic and PCB editors.
* **English-first** UI, built with Qt's internationalization system so the community can contribute translations (Spanish expected first).
* **Schematic editor:** placement, rotation, grid-snapped wiring, net labels, buses, multi-selection, copy/paste and *Undo/Redo*.
* **Library browser:** search and preview components.
* **Simulation controls:** *Play / Pause / Stop*, real-time speed indicator (e.g. *"35% real time"*) and direct interaction with canvas components while simulating.
* **Plots:** signal graph, oscilloscope and spectrum with `QPainter` in the MVP. From Phase 2, waveforms and Bode plots with **QCustomPlot** (GPL), wrapped behind a plotting interface so it can be replaced by a custom OpenGL renderer if performance demands it.
* **AI session indicator** and connection approval dialog.
* Symbol editor (Phase 2), multilayer PCB editor and embedded 3D viewer (Phase 3).

### `zener-contracts` — The System's Common Language
* **Intermediate Representations (IR):** JSON-serializable structures (`CircuitIR`, `BoardDoc`, `WaveformDataset`, `SimStream`, `AnalysisReport`) that fully decouple modules.
* **Command schema:** the command definitions shared by the GUI, the MCP server and tests (`specs/schemas/commands.json`). Command IDs and element UUIDs are assigned inside the command, so replaying the same commands always produces the same project (determinism).
* **Open project format:** A **project folder** with separate files in canonical JSON (stable key and element order), human-readable and `git`-friendly. The schema is documented in `specs/schemas/`:
  ```text
  my_project.zener/
  ├── project.json          # Metadata, settings, version
  ├── schematic.json        # Schematic sheets
  ├── board.json            # PCB (Phase 3)
  ├── library/              # Project-local components
  └── models/               # Project-local SPICE models
  ```
* **Differentiated numeric precision:** Geometric coordinates as 64-bit integers in nanometers (`int64_t`) to avoid rounding errors in PCB/Gerber; floating point (`double`) for physical quantities.
* **Decoupled pin mapping:** Explicit mapping between logical symbols (including multi-unit parts), SPICE subcircuit node order and physical footprint pads.
* **`IComponentResolver` port:** resolves a component reference (library ID + version) into its pins, pin mapping and simulation model. `zener-library` implements it and `zener-session` injects it into the netlist compiler, so `schematic` never depends on `library` directly.
* **SI unit normalization:** Safe translation of electrical values into SPICE syntax.

### `zener-schematic` — Schematic Capture & ERC
* Electrical graph with deterministic editing. Mutations are invoked only by `zener-session` commands, which own the shared *Undo/Redo* history.
* Electrical rule checks (**ERC**) evaluated incrementally while editing.
* Connectivity compiler to SPICE netlists and physical netlists. Component models and pin mappings are obtained through the `IComponentResolver` port defined in `contracts`.

### `zener-library` — Component Library
* Each component combines a **symbol**, a **simulation model** (SPICE or digital), an optional **footprint** and a **visual behavior** (how it animates from simulated values).
* **Declarative components:** each component is a JSON descriptor. Visual behavior is an expression over simulated values, e.g. `brightness = clamp(I(D1) / 20mA, 0, 1)`, not C++ code. New components need no recompilation, AI agents can read and create them, and no plugin system is needed for the MVP.
* **MVP:** a curated base library only.
* **Phase 2:** **importers** for KiCad symbols (`.kicad_sym`) and vendor SPICE models (`.model`, `.subckt`, `.lib`), a **graphical symbol editor** and a **wizard that binds a SPICE model's nodes to the symbol's pins**, so users can create their own components.
* MVP base library: resistors, capacitors, inductors, DC/AC/pulse sources, ground, diodes, LEDs, BJT/MOSFET transistors, switches, push buttons, potentiometers and op-amps.

### `zener-sim` — Simulation Engine (Interactive & Batch)
* **`libngspice`** runs in isolated worker processes (`zener-spice-worker`), **one per simulation**. `libngspice` keeps global state and cannot run several instances in one process, so process isolation is both a crash barrier (the app keeps running if a simulation fails) and the only way to run simulations in parallel.
* **Simulator client** (in-process): implements the `ISimulator` port, launches and supervises workers.
* **IPC with two channels:**
  * **Control:** JSON over a pipe/socket (*start / pause / set input / stop*, errors).
  * **Data:** a **shared-memory ring buffer** carrying the `SimStream` samples.
  * The protocol lives in a shared **`sim_ipc`** sub-target inside `modules/sim/`, linked by both the simulator client and `zener-spice-worker`, so it is never duplicated.
* **Interactive mode:** continuous transient simulation streamed to animate components and instruments. Pacing happens **inside the worker**, in ngspice's data callback, which throttles to wall-clock time. The UI reads the ring buffer at display rate (~60 Hz) with decimation.
* **Hot changes without stopping the transient:** interactive inputs are driven by ngspice **external sources** (`EXTERNAL` voltage/current sources whose value is read every timestep through the `GetVSRCData` / `GetISRCData` callbacks of `sharedspice.h`):
  * **Switches and push buttons:** voltage-controlled switches (with smooth transition/hysteresis to help convergence) driven by an external control source.
  * **Potentiometers:** behavioral elements whose wiper position comes from an external control source.
  * `bg_halt` / `alter` / `bg_resume` remain only as a fallback for parameters that cannot be modeled this way.
* **Behavior under load (user-selectable):**
  * **Accurate** (default): full precision. If the circuit is too heavy, the simulation runs in slow motion and the real-time indicator shows it.
  * **Real-time:** the worker limits the timestep to keep pace with the clock, with reduced accuracy. Its exact mechanism depends on the simulation spike below.
* **Technical spike first:** before `openspec/specs/sim/spec.md` is frozen, a minimal `zener-spice-worker` prototype must validate external-source inputs, convergence with abrupt switching, wall-clock pacing and the real-time mode on the reference circuits.
* **Batch mode:** operating point (`.op`), DC sweep (`.dc`), frequency analysis (`.ac`) and transient (`.tran`), with several simulations or sweeps in parallel.
* **Digital and mixed-signal simulation:** logic gates, flip-flops, counters and buses through ngspice's built-in event-driven **XSPICE** models, combined with the analog circuit.

### `zener-instruments` — Virtual Instruments
* Instruments placed on the schematic and wired to its nodes: **multimeter** (V, I, Ω), multi-channel **oscilloscope**, **function generator**, **power supply**, **logic analyzer** and **voltage/current probes**.
* **MVP scope:** multimeter (DC/AC RMS voltage and current, resistance) and a **2-channel oscilloscope** with edge trigger, timebase/volts-per-division controls, configurable sample rate and bandwidth, FFT spectrum and zoom/pan, and labeled **voltage and current probes** that both can read. The rest of the instruments arrive in Phase 2.
* They consume the interactive `SimStream` and show readings on the canvas or in floating panels.

### `zener-calc` — Engineering Calculations & Signal Processing
* **Basic metrics (MVP):** RMS (total and of the alternating part), mean, min/max, peak-to-peak, frequency and period, used by the MVP instruments.
* **Spectrum (MVP):** **FFT** of the oscilloscope channels, with a configurable number of points, computed off the writer thread. It shows one or two sides, the amplitude or the power of each line (V² RMS), and linear or decibel scales, with an optional anti-alias filter.
* **Waveform analysis (Phase 2):** ripple, dissipated power, rise time and Bode plots.
* **Analytical calculators:** trace width from current and temperature (**IPC-2152**), filters, dividers and basic thermal estimation.

### `zener-pcb` — Board Design & Manufacturing (CAM)
* **KiCad footprint importer:** native reading of `.kicad_mod` files (S-expressions).
* **Geometry engine:** copper pours, clearances, ratsnest and design rule checking (**DRC**) with `Clipper2` and `Boost.Geometry` (R-tree).
* **Standard output:** **Gerber RS-274X**, **Excellon** drill files and bill of materials (**BOM**).

### `zener-render3d` — 3D PCB Visualization
* Dynamic extrusion of board layers (FR-4 substrate, copper traces, pads, drills, solder mask) with **OpenGL 3.3+** and **GLM**.
* Loading and tessellation of **STEP (`.step`/`.stp`)** CAD models via **OpenCASCADE**, and complementary meshes (`.wrl`, `.obj`) via **Assimp**.
* Interactive orbit camera with lighting for visual inspection before manufacturing.

### `zener-ai-bridge` — Universal AI Integration
* **MCP (*Model Context Protocol*)** server over `stdio`, shipped as the `zener-mcp` executable and registered in whichever CLI the user already uses (Claude Code, Codex, Antigravity or any MCP-compatible client). **No API key required**: the user's CLI provides the model.
* **Relay mode (GUI open):** forwards commands and queries to the running instance's session server through the local socket, after the user approves the connection. Agent and user work on the same project in real time.
* **Headless mode (no GUI):** hosts `zener-session` and the domain in-process and operates directly on project folders (automation, CI, end-to-end tests). It does not link Qt GUI libraries.
* **Two tool layers:**
  * **Base tools**, generated from `specs/schemas/commands.json`, so the AI and the GUI always expose the same capabilities.
  * **Intent tools**, hand-written in `ai_bridge` because LLMs are poor at computing exact coordinates. Examples: `connect_pins("R1.2", "D1.A")` with automatic simple routing or net labels, and placement relative to other components. Each intent tool expands into base commands within **one transaction**, so it stays deterministic and undoable.
* Atomic, deterministic tools:
  * **MVP:** create and edit circuits, query the library, run ERC, start/stop the interactive simulation and read instrument values.
  * **Phase 2:** batch analyses, waveform metrics and calculations.
  * **Phase 3:** PCB synchronization, DRC and manufacturing export.

---

## 4. Architecture

Zener is a **hexagonal modular monolith with isolated simulation workers**: a single C++ core with no Qt dependency, entered only through a command bus, with the GUI and the MCP server as adapters, and ngspice running in separate processes.

### 4.1 Principles

1. **Single entry point:** every change goes through `zener-session` as a command. No client mutates an engine directly, so the GUI and AI agents can never diverge and *Undo/Redo* stays consistent.
2. **Commands as the contract:** commands are serializable data defined once in `specs/schemas/commands.json`. The GUI, the MCP tools and the tests all use that schema (SDD).
3. **Pure domain:** `contracts`, `schematic`, `library`, `sim` (client), `instruments`, `calc` and `pcb` are plain C++20 with **no Qt dependency**. Qt, ngspice, the file system and plotting are adapters behind ports (`ISimulator`, `IProjectStore`, `IPlotter`…). Benefits: lean headless mode, fast unit tests and CI without a display.
4. **Single writer:** commands are applied in order on one thread. The session server and other producers receive on their own threads and enqueue. No locks on the domain model, no race conditions. See [Section 4.4](#44-threading-model).
5. **Determinism:** UUIDs are assigned inside commands, so replaying the same commands yields the same project. This underpins reproducible tests and, from Phase 2, the command journal and crash recovery.
6. **Process isolation only where needed:** the only process boundary inside Zener is the simulation worker (required by ngspice's global state). Everything else runs in-process to avoid needless latency and complexity.

### 4.2 Executables

| Executable | Role | Links |
| :--- | :--- | :--- |
| `zener` | Desktop application. Hosts `zener-session` and the session server. | ui, session, domain |
| `zener-mcp` | MCP server over stdio. Relay to a running `zener`, or headless host when no GUI is open. | ai_bridge, session, domain (no Qt GUI) |
| `zener-spice-worker` | One simulation per process, wrapping `libngspice`. | contracts, sim_ipc, sim_worker, libngspice |

### 4.3 Module Dependencies

Each module is a CMake target with explicit `PUBLIC`/`PRIVATE` dependencies, so the build itself enforces the graph: if `ui` tries to include `sim` directly, compilation fails.

```mermaid
flowchart BT
    contracts
    schematic --> contracts
    library --> contracts
    calc --> contracts
    sim_ipc["sim_ipc"] --> contracts
    sim --> sim_ipc
    sim_worker["sim_worker<br/>(libngspice)"] --> sim_ipc
    instruments --> contracts
    instruments --> calc
    pcb --> schematic
    pcb --> library
    render3d --> pcb
    session --> schematic & library & sim & instruments & calc
    session -. "ZENER_ENABLE_PCB" .-> pcb
    ui --> session
    ui -. "ZENER_ENABLE_RENDER3D" .-> render3d
    ai_bridge --> session
```

* `sim_worker` is a sub-target inside `modules/sim/`, linked only by `zener-spice-worker`. It is the only target that links `libngspice`, so the `sim` client never does.
* `schematic` and `library` do not depend on each other: the netlist compiler receives an `IComponentResolver` (defined in `contracts`, implemented by `library`, injected by `session`).
* **Optional heavy modules:** `pcb` and `render3d` are behind CMake options `ZENER_ENABLE_PCB` and `ZENER_ENABLE_RENDER3D` (dashed edges), **off by default until Phase 3**. Phases 1 and 2 never pull in Clipper2, Boost.Geometry, OpenCASCADE or Assimp.

### 4.4 Threading Model

* **Writer thread:** in the GUI process, the single writer is the **Qt main thread**. Commands are small and fast (they only mutate the model), so applying them there keeps the UI and model consistent without synchronization. `zener-session` stays Qt-free: it uses an `IExecutor` port, implemented by a Qt adapter in `zener` and by its own event loop in headless `zener-mcp`.
* **Heavy work off the writer thread:** full ERC, netlist compilation, serialization, imports and DSP run on a worker thread pool over **immutable snapshots** of the model (structural sharing / copy-on-write, so snapshots are cheap). Their results come back as commands or events posted to the writer thread.
* **UI reads:** the UI reads the current model directly on the main thread (it is the writer). Background tasks only ever see snapshots.
* **Event delivery:** `EventBus` dispatches on the writer thread; producers on other threads (session server, simulator client) always enqueue rather than call into the model.

### 4.5 Build, Dependencies & Schema Sync

* **Dependencies:** **vcpkg in manifest mode** (`vcpkg.json` with pinned versions), integrated with `CMakePresets.json`. Reproducible builds locally and in CI, and the same setup for Windows/macOS in Phase 4. `libngspice` 45.2 is built on Linux by an overlay port in `ports/ngspice/`, because the vcpkg `ngspice` port is Windows-only; the overlay patches a memory leak of external sources. Windows and macOS keep that gap until Phase 4.
* **Presets:** `debug`, `release`, `headless` (no Qt GUI: builds only `zener-mcp`, `zener-spice-worker` and the domain), `asan` (address and undefined-behavior sanitizers) and `tsan` (thread sanitizer).
* **Schema → code:** `specs/schemas/*.json` is the source of truth. A **code generator** in `tools/` produces, at build time, the C++ command/IR structs with their JSON serialization and the MCP base tool definitions. **Conformance tests** validate that everything serialized by the C++ code matches the schemas. Generated code is never edited by hand.

### 4.6 Rejected Alternatives

* **Microservices / local server for everything:** adds latency and operational complexity with no benefit for a desktop app.
* **UI owns the model:** breaks headless mode and makes the shared AI session fragile.
* **Each engine exposed directly to MCP:** two public APIs per engine (UI and AI) and a broken shared *Undo*.

---

## 5. Project Structure (SDD + ODD)

Formal specifications (`openspec/` and `specs/schemas/`), the source of truth, are kept separate from the modular C++20 implementation (`modules/`). Code, specs and developer documentation are written in English.

```text
zener/
├── LICENSE                         # GNU GPLv3 text; the project is GPL-3.0-or-later
├── README.md                       # Overview and documentation
├── CMakeLists.txt                  # Modular build orchestration
├── CMakePresets.json               # Presets: debug, release, headless, asan, tsan
├── vcpkg.json                      # Dependency manifest (pinned versions)
├── cmake/                          # CMake modules: options, warnings, sanitizers, Find*.cmake
├── tools/                          # Schema codegen and validation, AppImage packaging
├── .github/workflows/              # CI: build, tests, AppImage on release
├── docs/                           # Product, architecture documentation and agent context
├── openspec/                       # [SDD] OpenSpec: functional specs and change workflow
│   ├── config.yaml                 # Project context and artifact rules
│   ├── specs/                      # Requirements and scenarios, one folder per module
│   │   ├── contracts/spec.md
│   │   ├── session/spec.md
│   │   ├── schematic/spec.md
│   │   ├── library/spec.md
│   │   ├── sim/spec.md
│   │   ├── instruments/spec.md
│   │   ├── calc/spec.md
│   │   ├── ui/spec.md
│   │   ├── ai_bridge/spec.md
│   │   ├── pcb/spec.md
│   │   └── render3d/spec.md
│   └── changes/                    # Proposed changes (proposal, design, tasks); archive/ when done
├── specs/                          # [SDD] Formal contracts
│   └── schemas/                    # JSON Schemas (Commands, Project, CircuitIR, BoardDoc, SimStream, MCP)
├── apps/                           # Executables (thin entry points)
│   ├── zener/                      # Desktop application
│   ├── zener-mcp/                  # MCP server (relay / headless)
│   └── zener-spice-worker/         # Isolated ngspice process
├── modules/                        # [ODD] Independent implementation per responsibility
│   ├── contracts/                  # Base types, units, IRs, command schema, project format, pin mapping
│   ├── session/                    # CommandBus, UndoStack, transactions, EventBus, session server, journal
│   ├── schematic/                  # Electrical graph, ERC, netlist
│   ├── library/                    # Declarative components, KiCad/SPICE importers, visual behavior
│   ├── sim/                        # Simulator client, sim_ipc (control + shared memory), interactive/batch
│   ├── instruments/                # Multimeter, oscilloscope, generator, logic analyzer
│   ├── calc/                       # Waveform post-processing and engineering calculators
│   ├── ui/                         # Desktop application (Qt 6, renderer abstraction)
│   ├── ai_bridge/                  # MCP server (relay + headless), tools generated from command schema
│   ├── pcb/                        # ECO, .kicad_mod importer, Clipper2, DRC, Gerber
│   └── render3d/                   # FR-4/copper extrusion and STEP loader (OpenCASCADE)
├── assets/
│   ├── shaders/                    # GLSL shaders for 2D and 3D rendering
│   ├── fonts/                      # UI typefaces
│   ├── translations/               # Qt translation files (community)
│   ├── library/                    # Base component library
│   └── sample_projects/            # Example and demo projects for users
└── tests/
    ├── smoke/                      # Build bootstrap checks: dependencies and system libngspice discovery
    ├── reference_circuits/         # Minimal circuits with expected analytical results
    └── integration/                # Headless end-to-end tests through MCP
```

* **`assets/sample_projects/` vs `tests/reference_circuits/`:** sample projects are educational and demo material shipped to users. Reference circuits are minimal circuits with known analytical results, used only for numerical regression testing.
* **Spec naming:** each folder in `openspec/specs/` maps 1-to-1 to a folder in `modules/`, with no numeric prefixes, so specs can be added or split without breaking links.

### 5.1 Module Layout

`modules/` and `apps/` play the role of a top-level `src/`. Inside, every module follows the same layout, separating its public API from its private implementation:

```text
modules/schematic/
├── CMakeLists.txt
├── include/zener/schematic/     # Public headers: the module's API
│   ├── Schematic.hpp
│   └── Erc.hpp
├── src/                          # Private implementation
│   ├── Schematic.cpp
│   ├── ErcRules.cpp
│   └── internal/                 # Private headers, never exposed
└── tests/                        # Unit tests for this module
    └── ErcTests.cpp
```

* **Build-enforced encapsulation:** other modules only see `include/` (`target_include_directories(<module> PUBLIC include PRIVATE src)`). Using another module's internals does not compile, which backs the dependency rules in [Section 4.3](#43-module-dependencies).
* **Unambiguous includes:** headers are namespaced by module, e.g. `#include <zener/schematic/Erc.hpp>`, so the origin of every type is explicit. C++ namespaces mirror the path (`zener::schematic`).
* **Tests next to the code:** each module's unit tests live in its own `tests/` and trace back to its spec in `openspec/specs/`. Cross-module tests stay in the top-level `tests/`.
* **Thin executables:** `apps/<name>/` contains only the entry point (`main.cpp`) and wiring. All logic lives in modules, so it can be tested and reused by the other executables.

---

## 6. Quality Strategy

Quality is part of every phase from the first commit:

* **Unit tests per module:** written with **GoogleTest**; each module's tests trace back to the requirements and scenarios in its spec (`openspec/specs/`), following SDD.
* **Reference circuits:** a suite of known circuits (voltage divider, RC charge, rectifier, op-amp amplifier, logic counter…) whose simulated results are compared against analytical or validated values within defined tolerances.
* **Headless end-to-end tests through MCP:** the MCP server in headless mode drives complete workflows (create → ERC → simulate → measure), using the same interface AI agents use.
* **Continuous integration (GitHub Actions):** build and run all tests on every pull request; build the **AppImage** on every release.

---

## 7. Distribution

* **Linux (first):** official **AppImage** per release, plus building from source with CMake.
* **Windows / macOS:** in Phase 4. The stack (Qt 6, OpenGL, ngspice) is chosen to be portable from day one.

---

## 8. Phased Roadmap

Development is incremental: each phase delivers a usable product that extends the previous one.

| Phase | Focus | Delivered Capability |
| :--- | :--- | :--- |
| **Phase 1 — MVP** | **Schematic + Interactive Simulation + Basic AI** | Simulation spike first (see `zener-sim`). Desktop app with schematic editor (wires, net labels, buses), curated base library, ERC, open project folder format, interactive simulation (*Play/Pause/Stop*, accurate/real-time modes) with animated components (LEDs, switches, push buttons, potentiometers), basic metrics and basic instruments (multimeter, 2-channel oscilloscope with FFT and power spectrum, voltage and current probes). Warnings when a part exceeds its absolute maximum voltage, current or power. Basic MCP server (base + intent tools) with live session and connection approval. AppImage. |
| **Phase 2** | **Analysis, Instruments & Authoring** | Batch analyses (`.op/.dc/.ac/.tran`) with waveforms and Bode plots, DSP calculations, full instrument set (function generator, power supply, logic analyzer), digital/mixed-signal simulation, more animated components (7-segment displays, LCD, motors, relays, buzzer), KiCad symbol and SPICE model importers, symbol editor and SPICE model binding wizard, command journal and crash recovery, expanded MCP tools. |
| **Phase 3** | **PCB, Manufacturing & 3D** | ECO synchronization, KiCad footprint import, routing, copper pours, DRC, Gerber/Excellon/BOM export and 3D viewer with STEP models. |
| **Phase 4** | **Cross-platform** | Official packaging and support for Windows and macOS. |
| **Future** | **Microcontrollers & more** | Firmware co-simulation (`.hex`/`.elf`) alongside the circuit; embedded terminal panel for AI CLIs; community translations. |

---

## 9. Open Decisions

* **Microcontrollers:** which families (AVR, ESP32, 8051, ARM…) and which emulation strategy, when that phase arrives.
* **Embedded terminal:** deferred. For now users run AI CLIs in their own terminal; revisit after the MVP based on feedback.
