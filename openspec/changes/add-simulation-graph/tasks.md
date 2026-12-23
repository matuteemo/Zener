# Tasks

All tasks belong to `TASK-023`, started by `@antigravity` and continued by `@claude` from task 2.1 on `@developer` order of 2026-12-23 (`docs/sync/020`).

## 1. Specification

- [x] 1.1 Stop until `@developer` approves this OpenSpec change (`proposal.md`, `specs/{contracts,library,schematic,session,ui}/spec.md`, `design.md`, `tasks.md`) in chat, and record the approval in `TASK-023`

## 2. Tests (Test-First)

- [x] 2.1 Add optional `current` to `specs/schemas/component.json`, add minimal declarations and empty stubs for `contracts::Sample`, `ISimulator::recentValues`/`recentCurrents`, `schematic::nameNets` and `ISession::samples`, extend `FakeSimulator` in `SessionFixture.hpp` without changing existing assertions, and write new unit tests for `contracts`, `library` (`ComponentLibraryTests`, `ShippedComponentLibraryTests`, `RealComponentTests`), `schematic` (`NetlistCompilerTests`), `sim` (`SpiceSimulatorTests`) and `session` (`SessionTests`, `LiveCircuitTests`); verify all new backend tests build and fail under `headless`
- [x] 2.2 Write `WiringCanvasSimulationTests`, `SignalPlotTests` (including nearly-constant solver noise and `n` prefix), `MainWindowTests` (GoogleMock `ISession` on `offscreen`: `tick()` while `Paused`, *Play* after `Failed`, pin-anchored net selection after deleting an earlier component, canvas focus return after signal selection), `LiveWindowTests` (`MainWindow` + real `Session` + real worker reaching 12.75 mA on `D1`) and `ZenerAppSmokeTests` (`apps/zener --quit-after-startup` and missing-file reporting) against minimal UI declarations and empty stubs; verify all new UI tests build and fail under `debug`
- [x] 2.3 Stop until `@developer` approves all new tests in chat (`AGENTS.md` §4), and record the approval in `TASK-023`

## 3. Implementation

- [x] 3.1 Implement `library` `current` placeholder validation and shipped sensors in `assets/library/` (`dc_source`, `resistor`, `switch`, `led`), `schematic::nameNets` shared with `compileNetlist`, `SpiceSimulator` 5 s / 500-point 10 ms bucket history, and `Session::samples` (D1–D3); verify `headless`, `asan` and `tsan` build and pass their full test suites without modifying approved tests
- [x] 3.2 Implement live switch/LED rendering and gestures in `SchematicCanvas`/`CircuitPainter`/`Symbols`, `SignalPlot` (`QPainter`), `MainWindow` in `modules/ui` and the thin `apps/zener` executable + CMake wiring (D4–D6); verify all five presets (`debug`, `release`, `headless`, `asan`, `tsan`) build and pass their full test suites without modifying approved tests, and run the `release` measurement check (D7: repeat D3's resistor-chain table on the final code and verify `MainWindow::tick()` p99 < 4 ms with 500 visible samples) recording the figures in `design.md`

## 4. Verification and Audit

- [ ] 4.1 `@developer` runs `apps/zener`, draws or edits a circuit, starts the simulation, operates a switch, verifies LED brightness and the live signal graph (including *Pause* and *Stop*), and approves the result; `@claude` completes the cross-agent audit of `TASK-023`

## Workflow follow-up

- Archive `add-simulation-graph` after `TASK-023` passes cross-agent audit and `@developer` approval.
