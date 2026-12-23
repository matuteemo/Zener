# Design

## Context

See `proposal.md` for motivation and scope. Existing constraints from `openspec/specs/` and `add-session-core` (D4–D8, D13, D14):

* `ISession` exposes `execute(Command)`, `advance()`, `circuit()`, `nets()`, `simulation()` (`SimulationView`) and `subscribe(Event)`, all called on the Qt main thread.
* `SpiceSimulator` adapts `SimClient` to `contracts::ISimulator` and today keeps only the latest scalar value per channel.
* `NetlistCompiler` assigns SPICE node numbers (`"0"` for ground, `"1"`, `"2"`, …) internally without exposing the mapping to `session`.
* In `assets/library/`, `dc_source` (`V{ref}`) and `led` (`V{ref}_sense`) expose `#branch` currents in ngspice under `.save none`, whereas `resistor` and `switch` have no 0 V sense source yet.
* `SchematicCanvas` and `ParameterDialog` live in `modules/ui`, which today links `contracts` and Qt 6; `ui` unit tests run with `QT_QPA_PLATFORM=offscreen` via `draw(QPainter&)` and `toView(...)`.

## Goals / Non-Goals

**Goals:**
* Expose time-series signal samples (`V` for nets, `A` for components) through `ISession` without leaking SPICE naming rules into `ui` or `session`.
* Deliver the `apps/zener` desktop window backed exclusively by `session::ISession` (`AGENTS.md` §3.2, §3.11), with all UI logic testable offscreen via GoogleMock `ISession`.
* Keep `headless`, `asan` and `tsan` Qt-free and preserve every existing approved test assertion.

**Non-Goals:**
* Changing the `sim_ipc` protocol or `zener-spice-worker` executable.
* Adding `QCustomPlot`, `IPlotter`, multi-channel plotting, triggers, cursors or zooming on the signal plot.
* Modifying `tests/manual/wiring_window`.

## Architecture

```mermaid
flowchart TD
    APP["apps/zener (thin main.cpp)"] --> MW["MainWindow (modules/ui)"]
    APP --> LIB["ComponentLibrary (modules/library)"]
    APP --> SIM["SpiceSimulator (modules/sim)"]
    APP --> SES["Session (modules/session)"]
    MW --> ISES["ISession (modules/session)"]
    MW --> CANVAS["SchematicCanvas"]
    MW --> PLOT["SignalPlot (QPainter)"]
    MW --> DLG["ParameterDialog"]
    CANVAS --> PAINTER["CircuitPainter & Symbols"]
    SES --> SCH["Schematic & nameNets (modules/schematic)"]
    SES --> LIB
    SES --> ISIM["ISimulator (modules/contracts)"]
    SIM --> ISIM
    SIM --> CLIENT["SimClient (modules/sim)"]
    SCHEMA["specs/schemas/component.json"] --> CON["contracts (generated Formats + Sample)"]
    SCH --> CON
    LIB --> CON
```

## Decisions

**D1. `ISession::samples` contract and signal validity.** `ISession` gains:

```cpp
using Sample = contracts::Sample;
struct NetVoltage { std::size_t net{}; bool operator==(const NetVoltage&) const = default; };
struct ComponentCurrent { std::string componentId{}; bool operator==(const ComponentCurrent&) const = default; };
using Signal = std::variant<NetVoltage, ComponentCurrent>;

virtual std::optional<std::vector<Sample>> samples(const Signal& signal) const = 0;
```

* `contracts::Sample{double time{}; double value{};}` lives in `contracts` because `ISimulator` uses it too.
* The query is C++ only, like `simulation()`. It gets a schema when `zener-mcp` exposes it.
* Return contract depends on the circuit (not on whether a run is active) for validity, so the UI can populate its selector before a run:

| Case | Result |
| :--- | :--- |
| Known signal, `Running` or `Paused` | Buffered samples (empty vector before the first sample arrives) |
| Known signal, `Stopped` or `Failed` | Empty vector (consistent with brightness = 0) |
| Net index out of range, or net with no pin | `std::nullopt` |
| Ground net (`node == "0"`) | `std::nullopt` (voltage reference) |
| Unknown component UUID, or component without `current` (such as `ground`) | `std::nullopt` |

**D2. `ISimulator` port and 5 s / 500-point history in `SpiceSimulator`.** `ISimulator` gains `recentValues(std::string_view channel)` and `recentCurrents(std::string_view source)`, matching `latestValue` / `latestCurrent` (case-insensitive lookup; `#branch` suffix stays inside `sim`; unknown channel returns empty vector). ngspice names the voltage of a numeric node `V(3)`, so the lookup of channel `3` also accepts that form.
* `SpiceSimulator::advance()` stores samples per channel into 10 ms time buckets (`bucket = static_cast<std::int64_t>(std::floor(sample.time / 0.01))`), keeping the **last** received sample in each bucket so timestamps strictly increase and the latest sample is always present.
* After pushing, front entries older than `latestTime - 5.0` or exceeding 500 entries are popped. 500 buckets of 10 ms span 4.99 s to 5.00 s (~8 KB per channel).
* Every streamed channel is buffered so switching signals in the UI mid-run or while paused immediately shows its history.
* `stop()` clears the history, and `start()` already calls `stop()`.
* Alternatives rejected: history in `session` (would require pushing every raw sample across `ISimulator`); decimation in the worker (would change `sim_ipc`).

**D3. Shared net naming (`schematic::nameNets`) and component `current` sensors.**
* `schematic::nameNets(const contracts::Circuit&)` returns `std::map<std::size_t, std::string>` mapping each net index that touches at least one pin to its SPICE node name (`"0"` for ground). `compileNetlist` uses the same function so node names cannot diverge.
* `specs/schemas/component.json` gains optional `"current": { "type": "string" }`, validated for placeholders in `library` like `control` and `light.source`.
* Uniform sign rule: positive current flows from the first pin to the second pin of every component:

| Component | `current` source | Sample circuit, switch closed |
| :--- | :--- | :--- |
| `dc_source` | `V{ref}` | -12.75 mA |
| `switch` | `V{ref}_sense` (new 0 V source) | 12.75 mA |
| `resistor` | `V{ref}_sense` (new 0 V source) | 12.75 mA |
| `led` | `V{ref}_sense` (existing) | 12.75 mA |

* Alternative rejected: positive when a source delivers current. Breaks KCL sign uniformity and requires per-component sign rules.
* Measured cost (`docs/sync/020`, `release` worker, 16 ms poll, resistor chains):

| Resistors | Channels without / with sensors | Speed without / with |
| :--- | :--- | :--- |
| 10 | 8 / 28 | 100 % / 100 % |
| 50 | 28 / 128 | 100 % / 100 % |
| 100 | 53 / 253 | 100 % / 97 % |
| 200 | 103 / 503 | 100 % / 38 % |

* Sample circuit LED current stays 12.745 mA with sensors. When circuits exceed ~100 resistors in future sprints, resistor current can be computed from node voltages without a sensor.

**D4. `MainWindow` in `modules/ui`, thin `apps/zener`, and active-state `tick()`.** `MainWindow` takes `session::ISession&` and subscribes to `ISession` events.
* **Build-tree paths and startup errors:** `apps/zener/CMakeLists.txt` adds `add_dependencies(zener zener-spice-worker)` and passes `ZENER_LIBRARY_DIR="${PROJECT_SOURCE_DIR}/assets/library"`, `ZENER_SAMPLE_CIRCUIT_PATH="${PROJECT_SOURCE_DIR}/assets/sample_projects/switched_led.json"`, and `ZENER_SPICE_WORKER_PATH="$<TARGET_FILE:zener-spice-worker>"` (matching `LiveCircuitTests`, because the worker lives in `apps/zener-spice-worker/`, not beside `apps/zener/zener`). If loading the library or sample circuit fails, or the worker executable is missing at startup, `MainWindow` still opens (using an empty fallback resolver if needed), displays a readable error naming the path in its error/status readout and writes it to `stderr`. `apps/zener` imports both `Qt6::QWaylandIntegrationPlugin` and `Qt6::QOffscreenIntegrationPlugin` and supports `--quit-after-startup` (exiting with `0` only when all startup files and the worker loaded cleanly and the window is visible), enabling a deterministic offscreen smoke check of the real binary.
* `modules/ui/CMakeLists.txt` links `PUBLIC session Qt6::OpenGLWidgets Qt6::Widgets` (`Proposal.md` §4.3); `apps/zener` is enabled only under `ZENER_ENABLE_UI`.
* **Simulation controls:** *Play* sends `StartSimulation` when `Stopped` or `Failed`, and `ResumeSimulation` when `Paused`; *Pause* sends `PauseSimulation` when `Running`; *Stop* sends `StopSimulation` when `Running`, `Paused` or `Failed`.
* **Active-state `tick()`:** A 16 ms `QTimer` invokes `MainWindow::tick()`. When the simulation state is **active (`Running` or `Paused`)**, `tick()` calls `session.advance()` (so a worker dying during a pause is detected immediately rather than staying *Paused* until the next command), refreshes `SchematicCanvas::setSimulation(...)`, updates status labels and refreshes `SignalPlot` from `session.samples(...)`. Exposing `tick()` allows deterministic unit tests.
* **Pin-anchored signal selector and canvas focus:** The Signal dock `QComboBox` rebuilds on `Event::CircuitChanged`. Because net indices in `CircuitNets` shift when an earlier component is deleted, `MainWindow` anchors a selected net by `(componentId, pinIndex)` of one of its pins and resolves its new net index from `session.circuit()` and `session.nets()` on each `CircuitChanged` (`ISession` does not change). Net items display a color swatch matching the canvas net color and connected pins (e.g. `V(V1.positive, S1.1)`); component items list non-ground components in reference order (`I(D1)`, `I(R1)`, `I(S1)`, `I(V1)`). Choosing an item in the combo box returns keyboard focus to `SchematicCanvas` so `Space` toggles a selected switch instead of reopening the dropdown.
* `Clear` sends `DeleteElements` containing every component and wire ID from `session.circuit()`.

**D5. Live visuals and switch gestures on `SchematicCanvas`.** `SchematicCanvas` gains `setSimulation(session::SimulationView view)`, defaulting to `SimulationState::Stopped` with empty maps so all existing tests pass unchanged.
* **Switch:** open draws the angled blade; closed draws a horizontal blade joining both terminals.
* **LED:** brightness `b` in `[0, 1]` blends a warm, non-neon amber fill (`#d97724`) and subtle halo over the diode body with opacity proportional to `b` (`b == 0` paints no glow).
* **Gestures:** while `Running` or `Paused`, active placement/wire/drag state is cleared, editing gestures emit nothing, and a plain left-click on a switch body emits `SetSwitch{id, !closed}`. In any simulation state, pressing `Space` emits `SetSwitch{id, !closed}` for each selected `switch`.

**D6. `SignalPlot` with `QPainter`.** A `QWidget` in `modules/ui` exposing `setSignal(QString label, QString unit)`, `setSamples(std::vector<session::Sample> samples)`, `draw(QPainter&)` and `std::optional<QPointF> toView(session::Sample sample) const`.
* **Window:** fixed `5.0 s` width (`[0.0, 5.0]` until `t_last > 5.0`, then `[t_last - 5.0, t_last]`).
* **Vertical range:** `[minVal, maxVal]` padded by 10 % on both sides. Because real SPICE steady-state nodes drift numerically (e.g. `1.43388 V` varying by `7.4e-10 V`), a signal is treated as constant when `maxVal - minVal <= std::max(1e-6 * scale, 1e-12)` with `scale = std::max(std::abs(minVal), std::abs(maxVal))`; its range expands symmetrically around `(minVal + maxVal) / 2` by `std::max(scale * 0.1, 1e-3)` so it draws centered instead of amplifying solver noise.
* **Units & palette:** formats ticks and latest readout with SI prefixes (`n`, `µ`, `m`, base unit) so open-switch currents such as `11 nA` read cleanly, using muted non-neon colors matching `CircuitPainter` (`#f5f4ef` background, `#dcdbd3` grid, `#2f343b` ink, `#2b6cb0` trace).

**D7. Measurements and responsiveness limits.** Before closing `TASK-023`, a `release` measurement run (`LABELS ngspice measurement`, excluded from default `ctest --preset` runs by `CMakePresets.json`) repeats D3's 10/50/100/200-resistor sensor cost table on the final code and measures `MainWindow::tick()` on `offscreen` with 500 visible `SignalPlot` samples over at least 300 frames, verifying **p99 < 4 ms** (well within the 16 ms frame budget). Final measured numbers are recorded in this section.
* Measured on 2026-12-23 in `release` with the final code. `WindowMeasurementTests`: p99 of `tick()` 0.004 ms with a mock session, and p99 of drawing the graph and the canvas 0.6 ms. `SensorCostMeasurementTests` (one series chain, 16 ms poll, five runs of the case of 100 with sensors):

| Resistors | Speed without / with sensors | p99 of `advance()` and queries with sensors |
| :--- | :--- | :--- |
| 10 | 100 % / 100 % | 1.9 ms |
| 50 | 100 % / 99 % | 1.9 ms |
| 100 | 99 % / 70 % | 2.6 ms |
| 200 | 99 % / 29 % | 2.2 ms |

* A frame stays below 4 ms in every case. The speed with 100 and 200 resistors is lower than in the probe of D3, whose chains had fewer channels for each resistor, so sensors slow the run somewhere between 50 and 100 resistors.

## Traceability

| Capability / Requirement | Test suites |
| :--- | :--- |
| `contracts` — `Current source in a component descriptor` | `ContractsConformanceTests`, `ContractsJsonTests` (new cases) |
| `library` — `Measured current` | `ComponentLibraryTests`, `ShippedComponentLibraryTests`, `RealComponentTests` (label `ngspice`, new cases) |
| `schematic` — `Names of the nets` | `NetlistCompilerTests` (new cases) |
| `sim` adapter (D2) | `SpiceSimulatorTests` (label `ngspice`, new cases) |
| `session` — `Signal samples` | `SessionTests` (fake simulator) and `LiveCircuitTests` (label `ngspice`, real worker), new cases |
| `ui` — `Selection` (modified), `Switch display and operation`, `Light display` | `WiringCanvasSimulationTests` (new, `offscreen`, `debug` & `release`) |
| `ui` — `Signal graph` | `SignalPlotTests` (new, `offscreen`, `debug` & `release`) |
| `ui` — `Simulation window` | `MainWindowTests` (GoogleMock `ISession`), `LiveWindowTests` (real `Session` + worker, label `ngspice`), and `ZenerAppSmokeTests` (`apps/zener --quit-after-startup`), all `offscreen` in `debug` & `release` |

## Risks / Trade-offs

* [A transient spike starting and ending inside a 10 ms bucket can be missed] → Acceptable for DC + switch circuits in MVP; when AC sources arrive, keeping min/max per bucket solves it without changing `ISession`.
* [Current sensors on every resistor slow down circuits beyond ~100 resistors] → Acceptable for MVP educational/prototype circuits; compute resistor current from node voltages when scaling past 100 resistors.
* [Replacing `QPainter` with `QCustomPlot` later touches `SignalPlot` internals] → Keeping `SignalPlot` behind `setSignal`/`setSamples` confines any future swap to one widget.
