# Tasks

## 1. Reusable `RotaryKnob` Widget

- [x] 1.1 Add minimal `RotaryKnob` header/stub and CMake wiring in `modules/ui/`, and write `modules/ui/tests/RotaryKnobTests.cpp` covering vertical drag, `Shift` fine adjustment, scroll wheel (`Decade125` 1-2-5 and `Linear`), double-click reset, click-on-value inline numeric editing (plain numbers, SI suffixes, invalid input recovery, `Esc` cancel), and `valueChanged`/`valueCommitted` signals; build `debug` and run `ctest --preset debug -R RotaryKnob` to confirm the new tests fail before implementation.
- [x] 1.2 Stop and present the `RotaryKnob` tests to the developer; wait for explicit approval in chat before implementing `RotaryKnob` (`AGENTS.md` §4).
- [x] 1.3 Implement `modules/ui/include/zener/ui/RotaryKnob.hpp` and `modules/ui/src/RotaryKnob.cpp` with matte slate `QPainter` rendering (bevel ring, muted accent arc, pointer notch, monospace clickable readout, inline `QLineEdit` editor, no `QGraphicsDropShadowEffect`) and verify `ctest --preset debug -R RotaryKnob` passes.

## 2. Dark Matte Display, Graticule Cache, and Statistics Overlay

- [x] 2.1 Update/extend `modules/ui/tests/OscilloscopePanelTests.cpp` (and add screen overlay/rendering tests) covering dark matte non-neon rendering of `OscilloscopeScreen` and `SpectrumPlot`, monospace overlay metrics (`Vpp`, `RMS`, `Min`, `Max`, `Mean`, `Frequency`, `V`/`A` units), toggling overlay visibility without emitting commands, cursor dragging while overlay is visible, and throttled vs immediate metric refresh; build `debug` and run `ctest --preset debug -R "Oscilloscope|InstrumentUi"` to confirm the new/updated tests fail.
- [x] 2.2 Stop and present the screen and overlay tests to the developer; wait for explicit approval in chat before implementing (`AGENTS.md` §4).
- [x] 2.3 Implement the dark matte palette, recessed bezel, DPR-aware static graticule `QPixmap` cache, batched `QPainterPath` traces, and semi-transparent top-right statistics overlay (with throttled readout updates) in `modules/ui/include/zener/ui/OscilloscopeScreen.hpp`, `modules/ui/src/OscilloscopeScreen.cpp`, and `modules/ui/src/SpectrumPlot.cpp`; verify `ctest --preset debug -R "Oscilloscope|InstrumentUi"` passes for screen/overlay cases.

## 3. Benchtop `OscilloscopePanel` Layout and Live Refresh Pipeline

- [x] 3.1 Update `modules/ui/tests/OscilloscopePanelTests.cpp` and `modules/ui/tests/InstrumentWindowTests.cpp` to cover the benchtop control deck (`V/div`, `Position`, `Time/div`, `Delay`, `Trigger level` as `RotaryKnob` controls alongside `Source`, `Bandwidth`, `Vertical divisions`, `Sample rate`, `Trigger` combos, `Hold`, `Spectrum`, `Cursors`, and `Stats` toggle), local display Hold behavior (freezing traces/metrics/spectrum across ticks without emitting a command, interactive cursors and `V/div`/`Position` while held, immediate resume), real-time drag coalescing, error handling with value restoration, and eliminating redundant per-tick `oscilloscopeSpectra()`/`oscilloscopeView(id, 1)` calls; build `debug` and confirm the new tests fail.
- [x] 3.2 Stop and present the updated panel and window tests to the developer; wait for explicit approval in chat before modifying `OscilloscopePanel` and `MainWindow` (`AGENTS.md` §4).
- [x] 3.3 Implement the benchtop horizontal layout, dark matte chassis styling, `Hold` display pause toggle and `HOLD` indicator, `RotaryKnob` integration with dynamic `Trigger level`/`Delay` drag sensitivity, frame-coalesced `ConfigureOscilloscope` commits, cached spectra info, and removal of 60 Hz `refreshSpectra()` calls in `modules/ui/include/zener/ui/OscilloscopePanel.hpp`, `modules/ui/src/OscilloscopePanel.cpp`, and `modules/ui/src/MainWindow.cpp`; verify `ctest --preset debug -R "Oscilloscope|InstrumentWindow|InstrumentUi|Multimeter"` passes.

## 4. Performance Verification and Multi-Preset Validation

- [x] 4.1 Add an oscilloscope rendering/tick frame-budget test in `modules/ui/tests/WindowMeasurementTests.cpp` (with developer approval before adjusting any benchmark assertions) verifying p99 tick and screen draw with two active channels and stats overlay stay within the 4 ms budget; run `ctest --preset debug -R WindowMeasurement`.
- [x] 4.2 Run full verification across `debug`, `release`, and `headless` presets (`cmake --build --preset <p> && ctest --preset <p> --output-on-failure`) and confirm `headless` still builds strictly without Qt and all suites pass.

## 5. Dedicated FFT Tab and Decibel (`dB`) Scale

- [x] 5.1 Add minimal `SpectrumPlot` scale stubs (`Scale::Linear`, `Scale::Decibels`, `toView`, `formatMagnitude`) and write failing unit tests in `modules/ui/tests/OscilloscopeScreenTests.cpp` and `modules/ui/tests/OscilloscopePanelTests.cpp` covering the dedicated `Oscilloscope`/`FFT` `QTabWidget`, auto-enabling spectrum on entering the FFT tab, logarithmic `dB` spacing (`20 log10`), zero-amplitude floor clamping, and local `dB` toggle updating peak readouts without emitting a session command; run `ctest --preset debug -R "Oscilloscope"` to confirm the new tests fail.
- [x] 5.2 Stop and present the FFT tab and `dB` scale tests to the developer; wait for explicit approval in chat before implementing (`AGENTS.md` §4).
- [x] 5.3 Implement `SpectrumPlot` `Linear`/`Decibels` scaling and refactor `OscilloscopePanel` display area into the dedicated `Oscilloscope`/`FFT` `QTabWidget` with the `dB` toggle; verify `debug`, `headless`, and `release` builds and test suites pass.

## Workflow follow-up

- Track Claude's response on `docs/sync/029-oscilloscope-realtime-controls-perf.md` (`[PERF-01]` and `[PERF-02]`) and verify once addressed.
- Open a pull request from `feat/redesign-oscilloscope-panel` targeting `develop` once implementation and verification are approved.
- Archive `redesign-oscilloscope-panel` via OpenSpec after review requirements are satisfied.
