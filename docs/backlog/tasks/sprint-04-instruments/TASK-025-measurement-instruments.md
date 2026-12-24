---
id: TASK-025
title: "Add the oscilloscope and the multimeter"
phase: mvp
sprint: sprint-04-instruments
module: instruments
owner: claude
auditor: antigravity
status: done
updated: 2026-12-23
signed_by: "@claude"
depends_on: [TASK-024]
openspec: add-measurement-instruments
created: 2026-12-23
---

# TASK-025 — Add the oscilloscope and the multimeter

## Goal
The user measures a running circuit with a two-channel oscilloscope, with metrics and spectrum, and with a multimeter.

## Scope
* **In scope:** the OpenSpec change `add-measurement-instruments`, in `openspec/changes/archive/2026-12-23-add-measurement-instruments/`.
* **Out of scope:** what its `proposal.md` leaves out.

## Target Files
* `assets/library/`, `specs/schemas/`, `tools/generate_contracts.py`
* `modules/{calc,instruments,contracts,library,schematic,sim,session,ui}/`
* `tests/real_components/`

## Test First
* Test files: those of tasks 2.1 to 2.3 and 6.1 of the change
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless --output-on-failure`

## Acceptance Criteria
* [x] Every scenario of the change has a test that passes
* [x] The five presets pass, with the exceptions of the log
* [x] An amplifier, both instruments and a resistance measurement work in the window of `zener`

## Audit Checklist
* [x] Respects `docs/Proposal.md` phase scope and module dependency graph
* [x] Core modules remain Qt-free and encapsulated (`AGENTS.md` §3)
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4), with the exceptions that `@developer` approved in the log
* [x] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-23 | in-progress | @claude — `@developer` approved the change in chat, with its three points, and required a configurable number of points for the FFT on its own thread. `@claude` builds the domain part and `@antigravity` the interface and the rest, after a handoff in `docs/sync/`
* 2026-12-23 | in-progress | @claude — `@developer` approved the domain tests in chat, with the changes in `ControlProtocolTests` and the resistance of 1 TOhm to the ground, and ordered the implementation of groups 3 to 5 and the measurement of what was still unmeasured
* 2026-12-23 | in-progress | @claude — domain implemented and measured (figures in `design.md`), handoff in `docs/sync/027`. In `headless`, `debug` and `release` only `LiveInstrumentTests.WiredChannelMeasuresTheSine` fails, in almost every run: the test does not wait for the trigger, and its correction waits for `@developer`. Under `asan`, both `ContinuousRunKeepsResidentMemoryBounded` also fail, as in `develop`. `RealTimeModeIsFaster` failed once under `tsan` with five suites at the same time and passed three times alone
* 2026-12-23 | in-progress | @claude — `@developer` approved in chat the correction of `WiredChannelMeasuresTheSine`, which now waits for the trigger and passes 20 of 20 times in each preset. The five presets pass without the tests labeled `timing` and `measurement`. Groups 3 to 5 are finished; group 6 belongs to `@antigravity`
* 2026-12-23 | in-progress | @claude — a code review found five errors in the domain part. `@developer` approved their six tests in chat, with the rule that the multimeter reads the present level when the latest 0.2 s are constant, and they are corrected
* 2026-12-23 | in-progress | @claude — `@antigravity` finished the interface (`docs/sync/027`). A real run with an amplifier, both instruments and a resistance measurement found six errors in the panels; `@developer` approved their tests in chat and they are corrected. Pull request: https://github.com/matuteemo/Zener/pull/45. Its approval and a try on a real display by `@developer` are still open
* 2026-12-23 | in-progress | @claude — eight new tests passed against the stubs, because they expect an empty result or code generated from the schemas, so they were never seen failing. `@developer` accepted them in chat as an exception: `NoSamplesGiveNoMetrics`, `FirstSampleStartsSettled`, `NoSamplesGiveNoValue`, `LimitIsAccepted`, `SameSettingsPublishNothing`, `SerializedCircuitWithInstrumentsConformsToItsSchema`, `CircuitWithInstrumentsReadsBackAsAnEqualValue` and `DescriptorWithoutAnInstrumentReadsBackWithoutIt`
* 2026-12-23 | in-progress | @claude — final runs: `debug`, `headless` and `tsan` pass. `HeavyLoadReportsItsSlowMotion` (`release`) and `AbruptChangesFollowTheAnalyticalResponse` (`asan`) failed once with two suites at the same time and passed alone, 5 and 300 times. Both `ContinuousRunKeepsResidentMemoryBounded` still fail under `asan`, as before this change
* 2026-12-23 | done | @claude — `@antigravity` reviewed the domain part and `@claude` the interface (`docs/sync/027`). `@developer` merged PR #45 and ordered to archive the change and close the task
