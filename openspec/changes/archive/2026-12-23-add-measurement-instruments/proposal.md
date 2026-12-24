# Proposal

## Why

Zener can plot signals but cannot measure them, and its history of one sample every 10 ms is too coarse to do so: a 1 V sine of 1 kHz reads 0.09 V RMS instead of 0.707 V. The MVP needs an oscilloscope and a multimeter that the user can trust.

## What Changes

* **Two instruments in the library**, placed and wired like any component:
  * `oscilloscope`: two channels and a common reference.
  * `multimeter`: voltage and resistance input, current input and common.
* **Source of each channel:** its wired pin or, chosen in its settings, a net or the current of a component. A chosen source replaces the pin and does not load the circuit.
* **Capture settings of each instrument:** sample rate from 1 kS/s to 1 MS/s (50 kS/s by default) and bandwidth of each channel (full by default). A rate above 50 kS/s needs a smaller simulation step, so it takes effect at the next *Play* and can slow the run.
* **Oscilloscope settings:** volts per division and position of each channel, time per division, number of vertical divisions (8 by default), horizontal delay and edge trigger (channel, slope, level, automatic or normal).
* **Metrics:** RMS, RMS of the alternating part, mean, minimum, maximum, peak-to-peak, frequency and period, over whole cycles.
* **FFT spectrum** of each oscilloscope channel, on its own thread, with a configurable number of points from 4 096 to 262 144 (65 536 by default).
* **Multimeter:** DC, AC and total values of a voltage or a current, and resistance with a test current. Its function can change during a run.
* **Commands and queries in the session** for everything above, so that the future MCP server can use them too.
* **Full-rate stream only for the measured signals.** The worker sends the others at one sample every 10 ms. Today a circuit with 151 channels already overflows the buffer between both processes.
* **Panels in the window** for both instruments, with cursors for time and voltage differences.

**Out of scope:**

* AC coupling, math channels, XY mode, more than two channels, single-shot trigger, duty cycle and rise time.
* Export of captures, project files, *Undo/Redo* and the MCP server.
* The other instruments of Phase 2. The present signal graph stays as it is.

**Decided by `@developer` on 2026-12-23:**

1. Oscilloscope and multimeter go together, in one change and one card.
2. Instruments are wired, and a node can also be chosen in their settings.
3. Frequency, period and both RMS values are added, and the FFT moves from Phase 2 to this change.
4. `@claude` builds the domain part and leaves a handoff in `docs/sync/`. `@antigravity` builds the interface, finishes the work and fixes directly whatever it finds, without returning corrections to `@claude`. It then answers in the same note, and `@claude` closes what is left on its side.

5. The resolution of the FFT matters: its number of points is configurable and it runs on its own thread, with a default taken from measurements (`design.md`, D7).
6. The three points below.

**Points approved with this proposal:**

1. **`docs/Proposal.md`:** sections 3 and 8 move the FFT, frequency and period to Phase 1.
2. **No plotting library.** An earlier change left QCustomPlot for this moment. The domain already gives the points of each column, so drawing them needs only `QPainter`.
3. **Test doubles.** `FakeSimulator` and `FakeSession` gain the new functions of their interfaces. Protocol tests move to version 3. No approved assertion about existing behavior changes, except for the count of seventeen components and the list of menus.

## Capabilities

### New Capabilities

- `calc`: metrics, cycle detection, spectrum, low-pass filter and resampling of a signal.
- `instruments`: capture, oscilloscope view and multimeter reading.

### Modified Capabilities

- `contracts`: settings of the instruments, their commands and the new fields of a component descriptor.
- `library`: the two instruments and pins that can stay unconnected.
- `schematic`: pins that can stay unconnected and a maximum step that can be reduced.
- `sim`: reduced and full-rate channels, and version 3 of the protocol.
- `session`: configuration and queries of the instruments.
- `ui`: menu, panels, cursors and spectrum.

## Impact

* **Code:** new `modules/calc` and `modules/instruments`; `specs/schemas/`, `tools/generate_contracts.py`, `assets/library/`, `modules/{contracts,library,schematic,sim,session,ui}` and `tests/real_components/`.
* **Dependencies:** none.
* **Existing circuits:** valid without changes, with the same netlist.
