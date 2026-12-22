---
id: TASK-023
title: "Run the drawn circuit and plot its signals"
phase: mvp
sprint: sprint-02-ui-first-slice
module: ui
owner: antigravity
auditor: claude
status: todo
updated: 2026-12-22
signed_by: "@claude"
depends_on: ["TASK-020", "TASK-022"]
openspec: null
created: 2026-12-22
---

# TASK-023 — Run the drawn circuit and plot its signals

## Goal
Let the user draw a circuit, run it, operate its switches and see a voltage or a current over time, before the full oscilloscope exists.

## Scope
* **In scope:**
  * The window uses `session` instead of `schematic`, so each gesture and each run goes through commands.
  * *Play / Pause / Stop*, with the state, the speed and the last error.
  * A gesture to open and close a switch, and an LED that shows its brightness.
  * Selection of a signal: the voltage of a net or the current of a component.
  * One graph of the selected signal over the latest seconds, with units, that stops with *Pause*.
  * From `@claude`: a `session` query with the recent samples of a signal, because its queries only give the state of switches and lights.
* **Out of scope:**
  * Oscilloscope and multimeter: trigger, timebase, volts per division, second channel, cursors and RMS values.
  * Bode plots, FFT and batch waveforms (Phase 2).

## Decisions Before Starting
* [ ] OpenSpec change proposed by `@antigravity` and approved by `@developer`: it adds a feature and changes schemas (`AGENTS.md` §6)
* [ ] Place of the graph, decided by `@antigravity` in its proposal: the wiring window of `tests/manual/` or the window of `apps/zener`
* [ ] Drawing of the graph, proposed by `@antigravity` and decided by `@developer`:
  * With `QPainter`, without a new dependency. Enough for a single signal.
  * With QCustomPlot, the library that `docs/Proposal.md` names for plots. It is a new dependency and also needs the `IPlotter` interface.
* [ ] `session` query agreed in `docs/sync/` and given its own card for `@claude`

## Target Files
* `specs/schemas/`
* `modules/contracts/`, `modules/session/`, `modules/ui/`
* `tests/manual/wiring_window/` or `apps/zener/`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. The samples of a signal are ordered in time and limited in number, and a new run starts without the previous ones.
  2. A signal that does not exist is rejected without changing the simulation.
  3. The graph shows the value and the time of known samples at the expected place, also with a constant signal and without samples.
  4. With the real worker, closing the switch of the sample circuit raises the LED current from about 0 to 12.75 mA in the samples, within 1 %.
* Verification command: to define in the OpenSpec change

## Acceptance Criteria
* [ ] `@developer` draws a circuit, runs it, operates a switch, sees the graph respond and approves the result
* [ ] The window stays responsive during a run
* [ ] The full suites of the five presets pass

## Audit Checklist
* [ ] No oscilloscope or Phase 2 feature is included
* [ ] The window changes the circuit and the simulation only through `session` (`AGENTS.md` §3)
* [ ] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [ ] Module encapsulation holds, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-22 | todo | @claude — Created on @developer order. Its OpenSpec change is not written yet
* 2026-12-22 | todo | @claude — Owner changed to `@antigravity`: @developer reminded that the graphical part belongs to it
