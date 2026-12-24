# Proposal

## Why

The current oscilloscope panel (`XSC1`) renders as a flat form of plain text inputs stacked beneath a light cream plot, which lacks the tactile ergonomics and visual clarity of a benchtop laboratory instrument. Turning channel and timebase parameters into real-time rotary controls with an integrated on-screen statistics overlay—while keeping live waveform rendering smooth—makes live circuit inspection faster and far more readable.

## What Changes

- Redesign `OscilloscopePanel` as a self-contained dark matte slate instrument window (including `SpectrumPlot` when visible) with subtle hardware depth (light bevels, recessed screen, muted non-neon high-contrast channel colors, and monospace numerical readouts).
- Introduce a reusable `RotaryKnob` Qt widget in `modules/ui/` for `V/div`, `Time/div`, `Position`, `Delay`, and `Trigger level`, supporting vertical mouse drag, scroll wheel adjustment, `Shift` fine-adjustment modifier, double-click reset to default, and click-on-value inline exact numeric editing.
- Replace the flat bottom control form with a benchtop layout separating the recessed display area (left, with dedicated **Oscilloscope** and **FFT** tabs) from tactile hardware control groups (right: Horizontal/Timebase, Trigger, CH1, CH2, and secondary acquisition controls).
- Support switching the **FFT** spectrum display and peak readouts between **Linear** amplitude and logarithmic **dB** scale without emitting session commands.
- Move per-channel live metrics (`Vpp`, `RMS`, `Min`, `Max`, `Mean`, `Frequency`) into a compact, semi-transparent, toggleable overlay anchored in the top-right corner of `OscilloscopeScreen`, with throttled readout updates so digits stay legible without obstructing primary waveform crests.
- Add a local display **Hold** (pause) toggle in the oscilloscope header bar to freeze the displayed waveform, trigger marker, statistics overlay, and spectrum while the simulation keeps running, keeping cursors and vertical scaling (`V/div`, `Position`) interactive on the frozen trace.
- Eliminate redundant per-frame spectrum copies and `oscilloscopeView` calls in `MainWindow` / `OscilloscopePanel`, cache the static oscilloscope graticule into a `QPixmap`, and coalesce live knob drag updates to protect frame timing and avoid flooding `session`.
- Coordinate a cross-boundary optimization with `session` / `instruments` (via `docs/sync/029-oscilloscope-realtime-controls-perf.md`) so view/trigger-only `ConfigureOscilloscope` commands do not resend `setFullSignals` IPC messages to the simulation worker.

### Out of Scope

- Visual redesign of `MultimeterPanel`, `SchematicCanvas`, `SignalPlot`, or global application theming (those keep their current appearance).
- Changes to `contracts`, JSON schemas (`specs/schemas/`), `instruments` DSP algorithms, or `session` public API (`ISession`).
- Any domain-side implementation inside `modules/session` or `modules/instruments` (owned by Claude and tracked separately in `docs/sync/029-oscilloscope-realtime-controls-perf.md`).
- Phase 3+ features or new oscilloscope measurement modes (e.g., math channels, XY mode, trigger holdoff).

## Capabilities

### New Capabilities

_(None — all new behaviors extend the existing `ui/instruments` capability.)_

### Modified Capabilities

- `ui/instruments`: Extend the oscilloscope panel requirement with real-time rotary knob interactions (drag, wheel, `Shift` fine adjustment, double-click reset, inline numeric edit), dark matte benchtop visual hierarchy with monospace readouts, dedicated Oscilloscope/FFT tabs with switchable Linear/dB FFT scale, a compact semi-transparent top-right statistics overlay with visibility toggle, and a local display Hold (pause) toggle.

## Impact

- **Affected modules**: `modules/ui/` (`OscilloscopePanel`, `OscilloscopeScreen`, `SpectrumPlot`, `MainWindow`, new `RotaryKnob` widget, `CMakeLists.txt`, and `modules/ui/tests/`).
- **Existing tests**: `modules/ui/tests/OscilloscopePanelTests.cpp` currently queries `QLineEdit` and `QLabel` controls directly by `objectName`; tests will be updated first and submitted for developer approval before implementation (`AGENTS.md` §4).
- **Dependencies**: None. Built strictly with existing Qt 6 (`QPainter`, `QWidget`, `QFontDatabase`, `QLineEdit`) — no new third-party dependencies.
- **Cross-module coordination**: `docs/sync/029-oscilloscope-realtime-controls-perf.md` requests skipping redundant `requestSignals()` IPC in `InstrumentBench::configure()` and evaluating metric-computation throttling in `Oscilloscope::view()`.
