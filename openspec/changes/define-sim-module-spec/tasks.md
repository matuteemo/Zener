# Tasks

Scope, acceptance criteria and audit checklists live in the backlog cards `TASK-011` to `TASK-014`; this list only orders the work. Decisions D1 to D9 are in `design.md`. The branch `feat/sim-live-hardening` holds the whole change and ends in one pull request. Groups 3 to 6 are one commit each, with the tests of that task, its code and its measurements.

## 1. Backlog

- [x] 1.1 Create the cards `TASK-011` to `TASK-014` from `docs/backlog/templates/task.md`, one for each of groups 3 to 6, and list them on a sprint board chosen by `@developer`. Verify each card links this change in its `openspec` field

## 2. Tests and baseline

- [x] 2.1 Write the tests of the four tasks with the minimal declarations they need. Verify that they build and that those of new behavior fail
- [x] 2.2 Verify that the tests of behavior that already works (speed during the warm-up and after a failure) fail under a targeted mutation
- [x] 2.3 Record the baseline of every measurement in `design.md`
- [x] 2.4 Stop until `@developer` approves this change and its tests in chat, and record the approval in the status log of each card

## 3. TASK-011: initialization isolation and temporary directory

- [x] 3.1 Implement D1 and D2 in the worker. Verify `WorkerIsolationTests` and `WorkerDcDividerTests` pass under `headless` and `asan`
- [x] 3.2 Record the results in `design.md` and commit the task

## 4. TASK-012: bounded memory and channel selection

- [ ] 4.1 Implement protocol version 2 with `channels` and `mode` (D4, D9). Verify `ControlProtocolTests` and `ControlChannelTests` pass under `headless` and `tsan`
- [ ] 4.2 Implement `.save none` and the channel filter in the worker (D3, D4). The worker reports `real_time` as an error until group 6 (D9). Verify `LiveChannelTests`, `LiveMemoryTests` and every `WallClock` suite pass under `headless`
- [ ] 4.3 Run the memory cases of the `measurement` label, record the results in `design.md` and commit the task

## 5. TASK-013: step limit after an input change

- [ ] 5.1 Register `GetSyncData` in live mode and apply the ramp limit (D5). Verify `InputTransitionTests` and `SimIpcIntegrationTests` pass under `headless` and `asan`
- [ ] 5.2 Measure the RC error and the speed cost of a switched input, record the results in `design.md` and commit the task

## 6. TASK-014: Real-time mode

- [ ] 6.1 Implement the adaptive limit and the relaxed tolerance (D6). Verify `StepLimiterTests` under `headless` and `tsan`, and `RealTimeModeTests` under `headless` and `asan`
- [ ] 6.2 Verify that `ToleranceOfTheNetlistPrevails` fails when the worker inserts its option at the end of the netlist
- [ ] 6.3 Measure 200 and 300 sections, with and without `set_input`, record speed and amplitude errors at `out` and `t3` in `design.md` and commit the task

## 7. Integration checks

- [ ] 7.1 Verify the full suites pass under `headless`, `asan`, `debug` and `release`, and under `tsan` with `ngspice` excluded
- [ ] 7.2 Verify that each requirement of `specs/sim/spec.md` names at least one existing test in the Traceability table, and that no measurement is pending
- [ ] 7.3 Open the pull request to `develop` and leave the audit note for `@antigravity`

## Workflow follow-up

- Archive the change after `@developer` approves the result of the four tasks. Archiving creates `openspec/specs/sim/spec.md`.
