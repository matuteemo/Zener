---
id: TASK-026
title: "Add real component limits and overload warnings"
phase: mvp
sprint: sprint-05-real-component-limits
module: library
owner: claude
auditor: antigravity
status: done
updated: 2026-12-24
signed_by: "@claude"
depends_on: [TASK-025]
openspec: add-real-component-limits
created: 2026-12-24
---

# TASK-026 — Add real component limits and overload warnings

## Goal
The library has parts that can be bought, and a run warns when a circuit exceeds the absolute maximum of one of them.

## Scope
* **In scope:** the OpenSpec change `add-real-component-limits`, in `openspec/changes/add-real-component-limits/`.
* **Out of scope:** what its `proposal.md` leaves out.

## Target Files
* `assets/library/`, `specs/schemas/component.json`
* `modules/{contracts,library,schematic,sim,session,ui}/`
* `tests/real_components/`

## Test First
* Test files: those of tasks 2.1, 3.1, 4.1, 5.1 and 6.1 of the change
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless --output-on-failure`

## Acceptance Criteria
* [ ] Every scenario of the change has a test that passes
* [x] The five presets pass
* [ ] An overloaded resistor, a coil without a diode, an LM358 at 12 V and an AD620 with a bridge work in the window of `zener`

## Audit Checklist
* [ ] Respects `docs/Proposal.md` phase scope and module dependency graph
* [ ] Core modules remain Qt-free and encapsulated (`AGENTS.md` §3)
* [ ] Tests written first and untouched to force a pass (`AGENTS.md` §4), with the exceptions that `@developer` approves in the log
* [ ] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-24 | in-progress | @claude — `@developer` approved the change in chat, after its four points were presented, and ordered to start. The fix of the solver tolerances is approved too, and goes before group 3 on its own branch
* 2026-12-24 | in-progress | @claude — task 1.2: a live run of the `release` worker with one of each device streamed `@r[p]`, `@r[i]`, `@d[p]`, `@d[id]`, `@q[p]`, `@q[ic]` (NPN and PNP), and `@m[p]`, `@m[id]` (N and P channel, VDMOS), without dropped samples. The values agree with the currents of the sources. The collector current of the PNP is negative, so its limit needs both signs
* 2026-12-24 | in-progress | @claude — tests of task 2.1 written, waiting for `@developer`. Under `headless`, the 15 cases of validation fail as expected. Another 16 cases pass from the start, because the code that reads and writes the format is generated from the schema: `SerializedDescriptorWithARealPartConformsToItsSchema`, `DescriptorWithARealPartReadsBackAsAnEqualValue`, `DescriptorWithoutARealPartReadsBackWithoutIt`, `RealPartIsResolvedAsWritten` and the twelve of `ElectricalTypeSurvivesARoundTrip`. The rest of `headless` passes and `debug` builds
* 2026-12-24 | in-progress | @claude — `@developer` approved the tests of task 2.1 in chat, with the 16 cases that pass from the start and the rule that a limit has exactly two pins, now also in the spec of `library`. Task 2.3 is implemented, and the 1017 tests of `headless` pass
* 2026-12-24 | in-progress | @claude — PR #52 (solver tolerance, `reltol=1e-5`) merged and brought to this branch. Tests of task 3.1 written, waiting for `@developer`: 121 cases fail under `headless`, among them the changed ones that the proposal lists. Three new tests pass from the start: `ShortedOutputDeliversALimitedCurrent`, `ComparatorSwitchesBetweenItsLimits` and `GenericLedHasNoPartAndNoLimits`. `IdealAmplifierHasTheExactGain` also passes with its new parameters. In a separate copy with trial models, the 1136 tests of `headless` without the timing ones pass
* 2026-12-24 | in-progress | @claude — `@developer` approved the tests of task 3.1 in chat, with the changed values and the three that pass from the start, and ordered the models. Tasks 3.3 to 3.6 are implemented in `assets/library/`. Without the timing tests, `headless` (1136) and `asan` (1130) pass; the timing ones pass in `headless`. In `debug`, five cases of `EveryParameterHasAReadableName` fail until group 6 names the new parameters. In `tsan`, `PushButtonConductsWhileItIsClosed` failed once: it fails at times with and without the models (5 and 6 of 80 runs), because the run can end before its input change arrives
* 2026-12-24 | in-progress | @claude — pads read from the data sheets, except the numbers of the diode and the LEDs, whose sheets do not number them (1 is the cathode, a convention). For the BS250P the sheet gives the order drain, gate, source without numbers. The model of `diode` keeps the values of a published Nexperia model, which `sources` does not state because the format has no such origin
* 2026-12-24 | in-progress | @claude — tests of task 4.1 written, waiting for `@developer`. Under `headless`, 24 cases fail as expected and the rest pass. The new rejection cases of `ControlProtocolRejectionTests` pass from the start, except the one without `limits`, because the stub rejects any message with limits. In a separate copy with a trial implementation, the 1169 tests of `headless` pass, the timing ones included. The tests fix two points that the spec leaves open: the highest value of a peak that has ended is still reported, and a limit of either sign averages the magnitude
* 2026-12-24 | in-progress | @claude — `@developer` approved the tests of task 4.1 in chat, with those two points, now also in the spec of `sim`. Tasks 4.3 and 4.4 are implemented. `headless` (1169, with the timing tests run alone) and `asan` (1162) pass, and `debug` keeps only its five known failures. In `tsan`, `PushButtonConductsWhileItIsClosed` and `WiperJoinedToAnOuterPinReachesBothEnds` failed. Both change an input during the run and depend on the load of the machine: under the same heavy load they fail 100 and 85 of 200 times without this change, and 93 and 93 with it
* 2026-12-24 | in-progress | @claude — tests of task 5.1 written, waiting for `@developer`. Under `headless` the 10 new cases fail as expected and the rest pass. In a separate copy with a trial implementation, the 1179 tests of `headless` pass, and the three live ones pass 12 times in a row. The query is `ISession::overloads()` and the event `Event::OverloadsChanged`. `FakeSession` of `ui` gets one line with the new query, because the tests of `ui` do not build without it
* 2026-12-24 | in-progress | @claude — `@developer` approved the tests of task 5.1 in chat and ordered the session. Task 5.3 is implemented. `headless` (1179, with the timing tests run alone), `asan` (1172) and `tsan` (931 of its preset and the 241 that use ngspice) pass, and `debug` keeps only its five known failures. A trial circuit with the 14 shipped components that have limits runs without unknown signals. `docs/sync/028` tells `@antigravity` that group 6 can start
* 2026-12-24 | in-progress | @antigravity — task 6.1 tests written (49 expected failures in `debug` across symbols, 25-component library panel, 12 new parameter labels, part/ratings dialog, and canvas/window overload marks). `@developer` approved the tests of task 6.1 in chat (task 6.2), and also approved updating the `output_offset_voltage` test literal from `"0.0004"` to `"4e-04"` to match `QString::number(..., 'g', QLocale::FloatingPointShortest)`. Task 6.3 implemented strictly inside `modules/ui/` and `apps/zener/main.cpp` (using `contracts::IComponentResolver` without linking `library` into `ui`); full `debug` suite passes (1824/1824). `docs/sync/028` marked `addressed` for `@claude` boundary check and group 7 integration
* 2026-12-24 | in-progress | @claude — review of group 6: `modules/ui` links only `session` and Qt, its sources include nothing from `library`, `sim` or `schematic`, and there are no code comments. No violation found
* 2026-12-24 | in-progress | @claude — task 7.1, presets on `6dd3aa2`: `debug` 1824, `release` 1824, `headless` 1179, `asan` 1172 and `tsan` 931, plus its 241 tests that use ngspice, all pass. The 7 timing tests and the 15 measurement tests of `release` pass when they run alone
* 2026-12-24 | in-progress | @claude — task 7.1, circuits. A temporary program loaded each one in the real `MainWindow` with the worker, without a display; the canvas was drawn to an image. Nobody has built them with the mouse yet, so that criterion stays open for `@developer`. Resistor of 100 Ohm and 0.125 W at 5 V: marked, 231 mW after three seconds, still rising to the 250 mW of theory because of the average of 1 s. Coil of 100 mH at 12 V without a diode: the 2N7000 is marked, 70.2 V of 60 V. LM358 at 12 V with a gain of 2 and 3 V at its input: 6.006 V, without marks. AD620 with 499 Ohm and a bridge that gives 12.43 mV: 1.246 V, without marks. The marks stay after a stop and disappear in the next run
* 2026-12-24 | in-progress | @claude — the coil circuit does not keep real time: in 8 s it advances 5.3 s, and 5.6 s with the previous MOSFET model. Without limits the result is the same, so the watch is not the cause
* 2026-12-24 | in-progress | @claude — task 7.2: PR #54 to `develop` is open, and `docs/sync/030` asks `@antigravity` for the audit. The PR conflicts with #53 in `MainWindow.cpp`; the merge that keeps both cases passes `debug` and `release` (1858 each) and waits for the commit of `@developer`, because the hook asks for a red run of the tests of #53. Task 7.1 stays open until the four circuits are built by hand
* 2026-12-24 | done | @claude — closed on `@developer` order in chat, with PR #54 merged and `add-real-component-limits` archived. Two points were still open and are not recorded as passed: nobody has confirmed the four circuits built by hand (task 7.1), and `@antigravity` has not answered the audit (`docs/sync/030`), so the audit checklist stays unsigned
