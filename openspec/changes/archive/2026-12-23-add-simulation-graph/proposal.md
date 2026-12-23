# Proposal

## Why

The core session, simulator adapter, component library and editable schematic canvas (`TASK-015` to `TASK-022`) are done, yet there is no desktop window in `apps/zener` to run a drawn circuit through `zener-session`, and `session` only exposes switch positions and LED brightness, so a signal graph has no waveform data. Delivering the full vertical slice in one change lets the user draw or load a circuit, run it live, operate switches, see LED brightness and plot any net voltage or component current before the virtual oscilloscope arrives.

## What Changes

* **`contracts` and `specs/schemas/component.json`:** Add an optional `current` field to `ComponentDescriptor`, add `contracts::Sample` (`time`, `value`), and extend `ISimulator` with `recentValues(channel)` and `recentCurrents(source)`.
* **`library` and `assets/library/`:** Validate placeholders in `current`, add 0 V current sense sources (`V{ref}_sense`) to `resistor` and `switch`, and declare `current` on `dc_source` (`V{ref}`), `switch`, `resistor` and `led` (`V{ref}_sense`) with positive current flowing from the first pin to the second (`ground` declares none).
* **`schematic`:** Expose `schematic::nameNets(circuit)` returning the SPICE node name of each net that touches at least one pin (`"0"` for ground), shared with `compileNetlist`.
* **`sim` (`SpiceSimulator`):** Keep up to 500 `Sample` points per channel in 10 ms buckets covering the trailing 5.0 s of simulated time, always retaining the latest value in each bucket and clearing history on `stop()`.
* **`session`:** Add the read-only query `ISession::samples(const Signal&)` (`NetVoltage{net}` in `V`, `ComponentCurrent{componentId}` in `A`), returning time-ordered samples while `Running` or `Paused`, an empty list when `Stopped` or `Failed`, and `std::nullopt` for unknown/unconnected nets, ground nets, unknown components or components without measured current.
* **Desktop window (`zener::ui::MainWindow` and `apps/zener`):** A main window in `modules/ui` wired strictly to `session::ISession`, launched by a thin `apps/zener` executable that loads the shipped library, creates `SpiceSimulator` and `Session`, and replays `assets/sample_projects/switched_led.json` on startup. Includes component placement actions, `Clear` via `delete_elements`, *Play / Pause / Stop*, state/speed/error display, parameter editing when stopped, and a 16 ms timer that advances `ISession` while `Running` or `Paused`.
* **Live component feedback and switch control on `SchematicCanvas`:** Renders open vs closed switches and LED brightness (warm non-neon palette) from `SimulationView`; left-clicking a switch body while `Running` or `Paused` emits `set_switch`; pressing `Space` when a switch is selected emits `set_switch` in any simulation state; editing gestures are suppressed while active.
* **Single-signal live plot (`zener::ui::SignalPlot`):** A `QPainter` widget inside a Signal dock panel with a dropdown selector (`QComboBox`) listing `"None"`, every connected non-ground net voltage (`V(...)`) and every non-ground component current (`I(...)`), plotting the trailing 5.0 s with SI units (`V` / `A`), freezing on *Pause* and clearing on *Stop* or restart.
* **Manual wiring utility unchanged:** `tests/manual/wiring_window` stays untouched as a standalone wiring utility.

**Out of scope:**

* **Virtual oscilloscope and multimeter:** trigger, timebase, volts per division, second channel, cursors and RMS/mean measurements.
* **Later MVP and Phase 2 features:** *Undo/Redo*, ERC, saving/opening project files, MCP server, batch analyses (`.op`/`.dc`/`.ac`/`.tran`), Bode plots, FFT, AC sources and custom themes/icons.

**Deviations asking `@developer` approval:**

1. **Plotting with `QPainter` instead of `QCustomPlot` behind `IPlotter` (`docs/Proposal.md` §3).** A single time-series trace over the last 5 seconds needs no external plotting library, avoids adding `qcustomplot` (and Qt print support) to `vcpkg.json`, and keeps offscreen tests fast. `QCustomPlot` and `IPlotter` are deferred to the sprint that introduces `instruments`.
2. **Single-agent ownership for `TASK-023` (`AGENTS.md` §1).** Per `@developer` order on 2026-12-23 (`docs/sync/020`), `@antigravity` implements both the backend and UI parts of `TASK-023` and `@claude` audits it.

Nothing in this change is implemented until `@developer` approves this proposal.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `contracts`: optional `current` field in `ComponentDescriptor`.
- `library`: measured current declaration, uniform pin-0-to-pin-1 sign rule, placeholder validation and shipped sensors on `dc_source`, `resistor`, `switch` and `led`.
- `schematic`: `nameNets` mapping each net with a pin to its SPICE node name (`0` for ground).
- `session`: read-only `samples` query for net voltages and component currents over the trailing 5 seconds.
- `ui`: live switch display and operation, LED brightness display, single-signal `QPainter` graph, `ISession`-backed simulation window advancing while active, and `Selection` clarification for clicking a switch while simulating.

## Impact

* **Code:** `specs/schemas/component.json`, `assets/library/`, `modules/contracts/`, `modules/library/`, `modules/schematic/`, `modules/sim/` (`SpiceSimulator` only; worker and IPC protocol unchanged), `modules/session/`, `modules/ui/`, `apps/zener/`, `tests/real_components/`, and root `CMakeLists.txt`.
* **Dependencies:** none. The `headless`, `asan` and `tsan` presets remain Qt-free.
* **Approved tests:** no existing assertion changes. `SessionFixture.hpp` (`FakeSimulator`) implements the two new `ISimulator` methods, and `SchematicCanvas` defaults to `SimulationState::Stopped`.
