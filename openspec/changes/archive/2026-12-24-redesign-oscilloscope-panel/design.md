# Design

## Context

See [proposal.md](proposal.md) for motivation and scope. Currently `OscilloscopePanel` stacks plain `QGroupBox` forms with `QLineEdit` fields below a light cream (`#f5f4ef`) `OscilloscopeScreen`, and `MainWindow::tick()` drives `panel->refresh()` plus `panel->refreshSpectra()` at 60 Hz. Live dragging of knobs adds rapid configuration updates on top of that 60 Hz loop, exposing redundant spectrum copies (`oscilloscopeSpectra()`), double `oscilloscopeView()` calls, and uncached graticule painting.

All UI changes remain strictly inside `modules/ui/` using Qt 6 (`QPainter`, `QWidget`, `QLineEdit`, `QFontDatabase`), preserving the `ISession` boundary (`AGENTS.md` §3.2, §3.4).

## Goals / Non-Goals

**Goals:**
- Deliver a benchtop dark matte slate oscilloscope panel (with matching dark `SpectrumPlot`) that feels physical through subtle bevels and gradients rather than heavy 3D effects.
- Provide a single reusable `RotaryKnob` widget (`modules/ui/`) with ergonomic mouse drag, wheel, `Shift` fine mode, double-click reset, and click-to-edit inline exact input.
- Keep live rendering smooth at 60 Hz by caching static screen geometry, removing redundant per-frame queries/copies, throttling visual stats readout updates, and coalescing knob drag commits.

**Non-Goals:**
- Changing `ISession`, `contracts`, `instruments`, or `session` in this branch (domain-side IPC deduplication is coordinated with Claude in `docs/sync/029-oscilloscope-realtime-controls-perf.md`).
- Applying the dark instrument theme to `SchematicCanvas`, `SignalPlot`, or `MultimeterPanel`.

## Decisions

### 1. Visual Hierarchy and Matte Non-Neon Palette

`OscilloscopePanel` becomes a horizontal benchtop instrument: left column (~70% width) holds the top instrument bar, recessed `OscilloscopeScreen`, cursor strip, collapsible dark `SpectrumPlot`, and status/error strip; right column (~30% width) holds tactile matte cards for **Horizontal / Timebase**, **Trigger**, **CH1 / CH2** (side-by-side or stacked compact cards), and **Acquisition** (`Vertical divisions`, `Sample rate`).

```mermaid
flowchart TD
    Root["OscilloscopePanel (Dark Slate Chassis #23272c)"]
    Root --> TopBar["Header Bar: Reference, Status/HOLD Badge, Hold, Cursors, Spectrum, Stats, Notices"]
    Root --> Body["Main Split (Horizontal)"]
    Body --> LeftCol["Display Column (~70%)"]
    Body --> RightCol["Control Deck (~30%)"]
    LeftCol --> DisplayTabs["Display QTabWidget (Oscilloscope Tab | FFT Tab)"]
    DisplayTabs --> TimeTab["Tab 1: OscilloscopeScreen + Cursor Readout"]
    DisplayTabs --> FftTab["Tab 2: SpectrumPlot + Linear/dB Toggle + Points/Peaks"]
    LeftCol --> AlertBar["Rate Warning & Error Strip"]
    RightCol --> TBCard["Timebase Card: Time/div Knob, Delay Knob"]
    RightCol --> TrigCard["Trigger Card: Level Knob, Channel, Slope, Mode"]
    RightCol --> ChRow["Channel Cards: CH1 & CH2 (V/div Knob, Pos Knob, Source, BW)"]
    RightCol --> AcqCard["Acquisition Bar: Vertical Divisions, Sample Rate"]
```

**Palette (zero neon colors, `GEMINI.md`):**
- Chassis outer: `#23272c`; deck cards: `#2b3036` with `#3c434d` top highlight and `#171a1e` bottom bevel.
- Recessed display (`OscilloscopeScreen` & `SpectrumPlot`): `#161b20`, minor graticule `#263038`, center axes `#394652`, readout ink `#d5dde5`, secondary ink `#8e9aa6`.
- CH1 trace & knob accent: muted cerulean `#5b9bd5`; CH2 trace & knob accent: muted ochre `#d1944c`; Trigger marker: muted brass `#b09a5b`; Cursors: muted sage `#7b9e93`; Errors: muted terracotta `#c4624d`.
- Typography: `QFontDatabase::systemFont(QFontDatabase::FixedFont)` for all numerical values, overlay metrics, cursor readouts, and knob labels.

**Alternative considered:** Using `QGraphicsDropShadowEffect` for depth. Rejected because Qt recomputes CPU blur per paint pass, degrading 60 Hz frame budgets. Pure 1–2 px bevel lines and subtle `QLinearGradient` / `QRadialGradient` fills achieve the matte hardware look at negligible cost.

### 2. Reusable `RotaryKnob` Widget Architecture

A single widget `zener::ui::RotaryKnob` (`modules/ui/include/zener/ui/RotaryKnob.hpp`, `modules/ui/src/RotaryKnob.cpp`) handles all five knob parameters via a lightweight configuration struct:

- **Scale modes**:
  - `Scale::Decade125`: snaps coarse steps along `1 - 2 - 5` decades (`V/div`, `Time/div`) bounded by `[minValue, maxValue]`. Holding `Shift` switches to continuous fine scaling (10% sensitivity) so arbitrary exact values (e.g., `2.5 V/div`) remain reachable both via drag and inline edit.
  - `Scale::Linear`: continuous adjustment (`Position` in divisions, `Delay` in seconds, `Trigger level` in V/A) with a configurable `stepSize` that `OscilloscopePanel` updates dynamically when `V/div` or `Time/div` changes (e.g., `Trigger level` step = `0.1 * triggerChannelVdiv`, `Delay` step = `0.1 * secondsPerDivision`).
- **Interaction model**:
  - **Vertical drag**: primary pointer gesture (`deltaY` upward increases value; avoids the center singularity and jumps of pure angular drag on mice and trackpads).
  - **Wheel**: advances one coarse step (`Decade125` or `stepSize`), or `0.1x` when `Shift` is held.
  - **Double-click**: resets to `defaultValue` and emits `valueCommitted`.
  - **Click on value label**: opens an inline `QLineEdit` directly over the monospace readout; accepts plain numbers or SI suffixes (`n`, `u`/`µ`, `m`, `k`, `M`, `G`) using a shared parser; `Enter` or focus-out commits; `Esc` cancels.
- **Signals**: `valueChanged(double)` during live drag/wheel and `valueCommitted(double)` on drag release, wheel step, double-click reset, or inline edit confirmation.

```mermaid
flowchart TD
    Idle["Idle (Dial + Monospace Value Label)"]
    Idle -->|"Mouse Press on Dial"| Drag["Dragging (Vertical Delta, Shift = 0.1x Fine)"]
    Drag -->|"Mouse Move"| UpdateLive["Update Value -> Emit valueChanged (Coalesced)"]
    UpdateLive --> Drag
    Drag -->|"Mouse Release"| Commit["Emit valueCommitted"]
    Commit --> Idle
    Idle -->|"Wheel Event"| Step["Apply 1-2-5 or Linear Step (Shift = 0.1x)"]
    Step --> Commit
    Idle -->|"Double Click on Dial"| Reset["Restore defaultValue"]
    Reset --> Commit
    Idle -->|"Click on Value Label"| Edit["Inline QLineEdit Active"]
    Edit -->|"Enter / Focus Out"| Parse["Parse Value -> Emit valueCommitted"]
    Parse --> Idle
    Edit -->|"Escape"| Cancel["Restore Previous Value"]
    Cancel --> Idle
```

### 3. On-Screen Statistics Overlay (`OscilloscopeScreen`)

Paint the overlay directly inside `OscilloscopeScreen::draw()` (top-right inside `plotArea()`, semi-transparent `rgba(18, 22, 27, 205)`, 1 px border `#38434f`) rather than mounting a child `QFrame`.

- **Why direct painting**: zero child-widget repaint overhead, automatically verified by `OscilloscopeScreen::draw(QPainter&)` tests, and inherently transparent to cursor drag hit-testing (`mousePressEvent` passes straight through to cursors).
- **Visibility toggle**: `Stats` toggle button in the panel header calls `screen->setStatsVisible(bool)` locally (no session command).
- **Testability**: expose `OscilloscopeScreen::statsOverlayText(std::size_t channel)` (or structured readout accessor) alongside `statsVisible()` so unit tests can assert exact formatted `Vpp`, `RMS`, `Min`, `Max`, `Mean`, and `Frequency` values deterministically without fragile pixel OCR.
- **Readout throttling**: `OscilloscopeScreen` stores the latest `OscilloscopeView` for waveforms at 60 Hz, while refreshing the cached formatted overlay text at most every ~180 ms during continuous updates (and immediately whenever settings change, simulation pauses/stops, or metrics transition from empty to valid).

### 4. Dedicated FFT Tab and Decibel (`dB`) Scale

The left display column hosts a dark-styled `QTabWidget` (`display_tabs`) with two full-height tabs:
- **Oscilloscope**: `OscilloscopeScreen` plus the monospace cursor strip, giving the time-domain waveform maximum vertical space.
- **FFT**: `SpectrumPlot` plus its FFT controls (`spectrum_enabled`, `spectrum_points`, `spectrum_db_scale`, `spectrum_info_label`, `ch1_peak_label`, `ch2_peak_label`). Switching to the **FFT** tab while `spectrum.enabled` is false enables spectrum acquisition automatically; disabling `spectrum_enabled` still stops backend FFT computation.

`SpectrumPlot` supports `Scale::Linear` (default) and `Scale::Decibels` (`20 * log10(amplitude)` clamped to a `-120 dB` floor with an auto-rounded 20 dB ceiling above the peak). Toggling `dB` is purely local to the UI (emits no session command) and updates both the plot grid/traces and peak readouts immediately.

### 5. Local Display Hold (Pause)

`OscilloscopePanel` owns a local `bool displayHeld{false}` toggle driven by a `Hold` button in the header bar (no `session` command emitted, simulation unaffected):

- While `displayHeld` is true, `refresh()` and `refreshSpectra()` skip querying/overwriting `screen->setView(...)` and `spectrumPlot->setSpectra(...)`, preserving the frozen `OscilloscopeView` and spectra even if simulation ticks continue or the run stops.
- `OscilloscopeScreen` renders a clear muted amber `HOLD` badge while held; cursors, the `Stats` visibility toggle, and `setSettings()` (`V/div`, `Position`) continue projecting the frozen column data in real time.
- Disabling `Hold` immediately calls `refresh()` and `refreshSpectra()` to display the current live (or stopped) state.

### 6. Real-Time Performance Pipeline

```mermaid
flowchart TD
    Tick["MainWindow::tick() (16 ms)"]
    Tick --> Advance["session.advance()"]
    Tick --> Refresh["panel->refresh() (Waveform + Trigger + Notices)"]
    Refresh --> ViewCall["session.oscilloscopeView(id, plotWidth)"]
    ViewCall --> ScreenUpdate["OscilloscopeScreen::setView()"]
    ScreenUpdate --> CacheCheck{"Graticule Cache Valid?"}
    CacheCheck -->|"No (Resize / Divs Changed)"| Rebuild["Rebuild Static Graticule QPixmap"]
    CacheCheck -->|"Yes"| Blit["drawPixmap(graticuleCache)"]
    Rebuild --> Blit
    Blit --> Traces["Draw CH1/CH2 Paths + Trigger + Cursors + Throttled Overlay"]

    SpecEvt["session Event::SpectrumReady"] --> SpecRefresh["panel->refreshSpectra() (Cached)"]

    KnobDrag["RotaryKnob::valueChanged()"] --> Coalesce["16 ms Frame Coalesce Timer"]
    Coalesce --> Apply["Execute ConfigureOscilloscope (No Duplicate Refresh)"]
```

Key UI-side fixes included in this change:
1. **Remove 60 Hz `refreshSpectra()` from `MainWindow::refreshInstruments()`**: spectra only change on `Event::SpectrumReady`, `Event::InstrumentChanged`, or simulation state transitions (`Stopped`/`Running`). Cache `lastSpectra` and `lastEffectiveRate` inside `OscilloscopePanel` so `updateSpectrumInfo()` never calls `oscilloscopeSpectra()` or `oscilloscopeView(id, 1)` during `refresh()`.
2. **Eliminate double refresh on `applySettings()`**: when `session.execute(ConfigureOscilloscope)` succeeds, `Session` emits `Event::InstrumentChanged`, which already updates open panels via `MainWindow::refreshInstrumentSettings()`. Guard against redundant immediate re-reads when the session notifies, while still refreshing when running standalone (e.g., unit tests with `FakeSession` that do not emit `InstrumentChanged`).
3. **Coalesce knob drag commands**: during continuous dragging, a single-shot 16 ms timer coalesces `valueChanged` events into at most one `ConfigureOscilloscope` per frame; `valueCommitted` flushes immediately if dirty. For `V/div` and `Position`, also update `screen->setSettings(pending)` immediately for zero-latency visual feedback.
4. **Static graticule `QPixmap` cache & batched trace paths**: rebuild the recessed background, bezel, and grid lines only on resize or grid-setting changes; render each channel with a `QPainterPath` rather than per-column `drawLine` calls.

## Risks / Trade-offs

- **[Risk] Changing `Time/div`, `Delay`, or `Trigger` while `Hold` is active cannot re-window the frozen `OscilloscopeView`** -> **Mitigation:** The setting is still saved through `session` so horizontal/trigger changes take effect immediately when `Hold` is released, while vertical scaling (`V/div`, `Position`) and cursors remain live on the frozen columns.
- **[Risk] `InstrumentBench::configure()` still calls `requestSignals()` on every `ConfigureOscilloscope` until Claude lands `sync-029`** -> **Mitigation:** Frame-rate coalescing (max ~60 commands/s, only while actively moving a knob) bounds IPC traffic immediately; `docs/sync/029-oscilloscope-realtime-controls-perf.md` tracks the backend fix so view/trigger updates become completely IPC-free.
- **[Risk] Existing `OscilloscopePanelTests` query `QLineEdit` and `ch1_metrics_label` by `objectName`** -> **Mitigation:** Update `OscilloscopePanelTests` first (and obtain explicit developer approval before modifying implementation files per `AGENTS.md` §4), keeping stable `objectName`s on `RotaryKnob` controls and remaining inputs (`sample_rate`, `vertical_divisions`, `ch*_bandwidth`, `ch*_source`, `trigger_*`).
- **[Risk] Dark oscilloscope panel contrasts with the light schematic canvas** -> **Mitigation:** Intended by design (self-contained benchtop instrument window); `SpectrumPlot` inside the same window shares the dark slate palette for internal coherence.
- **[Risk] High-DPI / fractional scaling blur on cached graticule `QPixmap`** -> **Mitigation:** Allocate the graticule cache at `size() * devicePixelRatioF()` and set `pixmap.setDevicePixelRatio(devicePixelRatioF())`, invalidating on DPR changes.
