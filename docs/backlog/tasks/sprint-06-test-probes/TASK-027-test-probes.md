---
id: TASK-027
title: "Add test probes for the oscilloscope and the multimeter"
phase: mvp
sprint: sprint-06-test-probes
module: session
owner: claude
auditor: antigravity
status: done
updated: 2026-12-26
signed_by: "@claude"
depends_on: [TASK-025]
openspec: add-test-probes
created: 2026-12-25
---

# TASK-027 — Add test probes for the oscilloscope and the multimeter

## Goal
The user marks points of the circuit with labeled probes, and the instruments offer only what is connected by a wire or a probe.

## Scope
* **In scope:** the OpenSpec change `add-test-probes`, in `openspec/changes/archive/2026-12-26-add-test-probes/`. Groups 5 and 6 belong to `antigravity`.
* **Out of scope:** what its `proposal.md` leaves out.

## Target Files
* `specs/schemas/{circuit,commands}.json`
* `modules/{contracts,schematic,instruments,session,ui}/`

## Test First
* Test files: those of tasks 2.1, 3.1, 4.1, 5.1 and 6.1 of the change
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless --output-on-failure`

## Acceptance Criteria
* [x] Every scenario of the change has a test that passes
* [x] The five presets pass
* [x] In the window of `zener`, both kinds of probe are read by the oscilloscope and the multimeter, also after they move during a run

## Audit Checklist
* [x] Respects `docs/Proposal.md` phase scope and module dependency graph
* [x] Core modules remain Qt-free and encapsulated (`AGENTS.md` §3)
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4), with the exceptions that `@developer` approves in the log
* [x] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-25 | in-progress | @claude — `@developer` approved the change in chat with the four points of its proposal, and ordered to start
* 2026-12-25 | in-progress | @claude — tests of task 2.1 written. Under `headless`, the 5 rejection cases failed as expected and the other 14 passed from the start, because the code that reads and writes the formats is generated from the schemas. `SampleFormats.hpp` changes its count of commands from 14 to 17. `debug` builds
* 2026-12-25 | in-progress | @claude — `@developer` approved the tests of task 2.1 in chat. Task 2.3 is implemented and all the tests of `contracts` pass
* 2026-12-25 | in-progress | @claude — tests of task 3.1 written, waiting for `@developer`. Under `headless`, the 35 new cases fail and the other 1277 pass, the 7 timing ones included. They fix two points that the spec leaves open: the 40 characters of a label are counted as letters and not as bytes, and a circuit whose last probe is deleted is equal to one that never had any
* 2026-12-25 | in-progress | @claude — `@developer` approved the tests of task 3.1 in chat with their two points, now in the spec of `schematic`. Tasks 3.3 to 3.5 are implemented and all the tests of `schematic` pass without changes
* 2026-12-25 | in-progress | @claude — tests of task 4.1 written, waiting for `@developer`. Under `headless`, the 23 new cases fail and the other 1312 pass, the 7 timing ones included. Every one of the 23 stops at the first probe command, because the stubs reject it. They fix one point that the spec leaves open: a rejected placement, movement or label of a probe has the code `invalid_probe`
* 2026-12-25 | in-progress | @claude — `@developer` approved the tests of task 4.1 in chat, with the code `invalid_probe`. Tasks 4.3 and 4.4 are implemented without changing any test. `headless` passes with 1335 tests, `asan` with 1307 and `tsan` with 1052. Groups 5 and 6 can start (`docs/sync/033`)
* 2026-12-26 | in-progress | @antigravity — `@developer` approved the tests of task 5.1 in chat (20 canvas probe cases in `WiringCanvasProbeTests.cpp` and 12 window probe cases in `MainWindowProbeTests.cpp`; all 32 failed before implementation while all 192 pre-existing canvas/window tests passed)
* 2026-12-26 | in-progress | @antigravity — task 5.3 implemented (`Probes.{hpp,cpp}`, `CircuitPainter`, `UiIcons`, `HitTest`, `SchematicCanvas`, `CanvasOperation`, `MainWindow`). `@developer` approved fixing 3 assertions in the new 5.1 tests (selecting `P1` before capturing `before` in the two drag-cancel tests, and checking `plot->samples()` instead of an uninitialized `plotImage` in `MainWindowProbeTests`). Under `debug`: `WiringCanvasTests` 161/161, `MainWindowTests` 63/63, `InstrumentUiTests` 81/81, `ShippedComponentUiTests` 356/356 pass
* 2026-12-26 | in-progress | @antigravity — `@developer` approved the tests of task 6.1 in chat, including the 3 changed source-list assertions (`OscilloscopePanelTests.SourceListWithoutConnectionsOrProbesOffersOnlyNotConnected` -> `{"Not connected"}`; `MultimeterPanelTests.VoltageSourceListWithoutConnectionsOrProbesOffersOnlyNotConnected` and `CurrentSourceListWithoutConnectionsOrProbesOffersOnlyNotConnected` -> `{"Not connected"}`) and 11 new cases in `InstrumentSourceProbeTests.cpp` (all 14 failed before implementation while 79 untouched cases passed)
* 2026-12-26 | in-progress | @antigravity — task 6.3 implemented (`InstrumentSources.{hpp,cpp}`, `OscilloscopeScreen.{hpp,cpp}`, `OscilloscopePanel.{hpp,cpp}`, `MultimeterPanel.{hpp,cpp}`). Under `debug`, all 2061/2061 tests pass (the timing test `OverloadTimingTests.FiftyWatchedResistorsRunInRealTime` verified serially after parallel `-j` contention), and `SignalChoices.cpp` / main graph selector remain untouched. Updated `docs/sync/033-test-probes-interface.md` to `addressed` for `@claude` boundary check and Group 7 integration
* 2026-12-26 | in-progress | @claude — review of tasks 5.3 and 6.3: no violation of the module boundaries. Task 7.1: `headless` 1335 tests, `asan` 1307, `tsan` 1052, `debug` 2061 and `release` 2061. `OverloadTimingTests.FiftyWatchedResistorsRunInRealTime` failed once in `debug` with the computer loaded, and passes alone
* 2026-12-26 | in-progress | @claude — task 7.1, RC circuit (1 V, 1 kHz, 1 kOhm, 1 uF) in the real window with the real session and `ngspice`, drawn offscreen and driven with mouse events by a temporary program. The source list had only `Not connected`, `TP1` and `TP2`. Voltage of the capacitor: 110.5 mV RMS in both instruments (111.1 expected). After moving the voltage probe to the source during the run: 705.5 mV (707.1 expected), and the other channel did not change. Current: 696.7 uA RMS in both (698.3 expected), with the opposite sign after moving the probe to the other pin. Not checked on a real screen
* 2026-12-26 | in-progress | @claude — pull request #63 to `develop` opened, and audit requested in `docs/sync/034`. The card waits for the audit and the approval of `@developer`
* 2026-12-26 | in-progress | @claude — `@antigravity` audited the domain part and found no defect that blocks the merge (`docs/sync/034`). It asked for three tests of behavior that the code already had: a probe on a wire without pins, and the held window of the normal trigger mode when either channel restarts. `@developer` approved them in chat. They failed with the code broken on purpose and pass with the real code: all 1317 tests of `headless`, and their suites in `debug`, `release`, `asan` and `tsan`
* 2026-12-26 | done | @claude — `@developer` ordered to archive the change and close the task in pull request #63, before its merge. The probes were not checked on a real screen
