---
id: TASK-023
title: "Run the drawn circuit and plot its signals"
phase: mvp
sprint: sprint-02-ui-first-slice
module: ui
owner: claude
auditor: null
status: done
updated: 2026-12-23
signed_by: "@claude"
depends_on: ["TASK-020", "TASK-022"]
openspec: "add-simulation-graph"
created: 2026-12-22
---

# TASK-023 — Run the drawn circuit and plot its signals

## Goal
Let the user draw a circuit, run it, operate its switches and see a voltage or a current over time, before the full oscilloscope exists.

## Scope
* **In scope (`@antigravity` — full vertical slice, audited by `@claude`):**
  * `contracts`, `library`, `schematic`, `sim` (`SpiceSimulator`) and `session`: optional `current` descriptor field and 0 V sense sources on `resistor` and `switch` (uniform pin-0-to-pin-1 sign rule), `schematic::nameNets`, 5 s / 500-point 10 ms bucket channel history in `SpiceSimulator`, and read-only `ISession::samples(Signal)` query.
  * `MainWindow` in `modules/ui` and thin `apps/zener` executable wired strictly to `session::ISession`, replaying `assets/sample_projects/switched_led.json` on startup and offering `Clear` via `delete_elements`.
  * *Play / Pause / Stop*, with the state, real-time speed and last error, plus a 16 ms timer calling `ISession::advance()` while `Running` or `Paused`.
  * Live switch display (open vs closed), switch toggle by clicking while simulating or pressing `Space` when selected in any state, and animated LED brightness (warm non-neon palette).
  * Signal dock with a dropdown selector for connected non-ground net voltages (`V(...)`) and non-ground component currents (`I(...)`).
  * Single-signal `QPainter` graph (`SignalPlot`) over the latest 5 s with SI units (`V` / `A`), auto-ranged vertical axis (including constant and empty signals), frozen on *Pause* and cleared on *Stop* or restart.
* **Out of scope:**
  * Oscilloscope and multimeter: trigger, timebase, volts per division, second channel, cursors and RMS values.
  * `QCustomPlot` and `IPlotter` (deferred to the `instruments` sprint as a temporary deviation from `docs/Proposal.md` §3).
  * Bode plots, FFT, AC sources and batch waveforms (Phase 2).

## Decisions Before Starting
* [x] OpenSpec change `add-simulation-graph` (backend + UI) approved by `@developer` (`AGENTS.md` §6)
* [x] Place of the graph, confirmed by `@developer` (2026-12-23): `apps/zener` (`MainWindow` over `ISession`), keeping `tests/manual/wiring_window` as a manual utility
* [x] Drawing of the graph, confirmed by `@developer` (2026-12-23): `QPainter` in `modules/ui`, no new dependency (temporary deviation from `docs/Proposal.md` §3)
* [x] Switch and signal UX, confirmed by `@developer` (2026-12-23): click switch while simulating + `Space` when selected in any state; dropdown selector in the Signal dock
* [x] Ownership & current sensors, confirmed by `@developer` (2026-12-23): `@antigravity` implements the entire `TASK-023` (including `session` and 0 V sensors on `resistor`/`switch` with uniform pin-0-to-pin-1 sign rule); `@claude` audits it

## Target Files
* `specs/schemas/component.json`, `assets/library/`
* `modules/contracts/`, `modules/library/`, `modules/schematic/`, `modules/sim/`, `modules/session/`, `modules/ui/`
* `apps/zener/`, `tests/real_components/`, `CMakeLists.txt`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. `ISession::samples` returns up to 500 time-ordered samples over the trailing 5 s, clears on stop/new run, freezes on pause, and returns `std::nullopt` for unknown/ground/non-measuring signals without changing the simulation.
  2. With the real worker, closing `S1` in the sample circuit raises `S1`, `R1` and `D1` currents from below 0.1 mA to 12.75 mA and `V1` to -12.75 mA (within 1 %), and the positive-pin net of `V1` measures 5 V when open.
  3. `SchematicCanvas` renders open vs closed switches and three distinct LED brightness levels, toggles a switch on click while simulating and on `Space` in any state, and blocks editing gestures while simulating.
  4. `SignalPlot` maps known samples proportionally in time and value over the 5 s window with units, centers constant signals without error, and renders an empty state without samples.
  5. `MainWindow` drives Play/Pause/Resume/Stop, `Clear` (`delete_elements`), error display, signal selector contents, periodic `tick()` advancing while `Running` or `Paused`, pause-freeze and stop-clear strictly through `ISession`.
* Verification command:
  * `cmake --preset headless && cmake --build --preset headless && ctest --preset headless -R "Contracts|Library|RealComponent|NetlistCompiler|SpiceSimulator|Session|LiveCircuit" --output-on-failure`
  * `cmake --preset debug && cmake --build --preset debug && ctest --preset debug -R "WiringCanvas|ParameterDialog|SignalPlot|MainWindow|LiveWindow|ZenerAppSmoke" --output-on-failure`

## Acceptance Criteria
* [x] `@developer` draws a circuit, runs it, operates a switch, sees the graph respond and approves the result
* [x] The window stays responsive during a run (`MainWindow::tick()` p99 < 4 ms in `release` with 500 plotted samples, and D3's sensor-cost table repeated on the final code)
* [x] The full suites of the five presets pass

## Audit Checklist
* [x] No oscilloscope or Phase 2 feature is included
* [x] The window changes the circuit and the simulation only through `session` (`AGENTS.md` §3)
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4); `@developer` approved one correction and accepted the exceptions listed in PR #38
* [x] Module encapsulation holds, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-22 | todo | @claude — Created on @developer order. Its OpenSpec change is not written yet
* 2026-12-22 | todo | @claude — Owner changed to `@antigravity`: @developer reminded that the graphical part belongs to it
* 2026-12-23 | todo | @antigravity — Proposed OpenSpec change `add-simulation-graph` (`apps/zener` + `QPainter`) and specified the `session` samples query in `docs/sync/020`; waiting for `@developer` approval
* 2026-12-23 | todo | @antigravity — Folded the backend part (`contracts`, `library`, `schematic`, `sim`, `session`) and `[UI-02]` into `add-simulation-graph` per `@developer` order and `docs/sync/020`; waiting for `@developer` approval
* 2026-12-23 | in-progress | @antigravity — 1.1: `@developer` approved `add-simulation-graph` in chat and ordered the tests
* 2026-12-23 | in-progress | @claude — `@antigravity` has no quota left, so `@developer` ordered `@claude` to continue. 2.1 and 2.2: all tests written and seen failing against stubs; waiting for the approval of `@developer` (2.3)
* 2026-12-23 | in-progress | @claude — 2.3: `@developer` approved all new tests in chat and ordered the implementation
* 2026-12-23 | in-progress | @claude — 3.1 and 3.2 implemented and measured. In the five presets only `SessionTests.VoltageSamplesFollowTheNamedNet` fails: it expects node `1` for the source, but the compiler names it `3`; its correction waits for `@developer`
* 2026-12-23 | in-progress | @claude — `@developer` approved correcting node `1` to `3` in `VoltageSamplesFollowTheNamedNet`; the five presets pass completely. Waiting for the manual check of `@developer` (4.1)
* 2026-12-23 | done | @claude — 4.1: `@developer` tried the window by hand, approved the result and closed the task without the cross-agent audit, because `@antigravity` has no quota. The audit checklist was checked by its own implementer
