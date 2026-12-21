# Tasks

Scope, acceptance criteria and audit checklists live in the backlog cards `TASK-011` to `TASK-014`; this list only orders the work. Decisions D1 to D9 are in `design.md`. Every group follows `AGENTS.md` §4: tests, developer approval, code.

## 1. Backlog

- [ ] 1.1 Create the cards `TASK-011` to `TASK-014` from `docs/backlog/templates/task.md`, one for each of groups 2 to 5, and list them on a sprint board chosen by `@developer`. Verify each card links this change in its `openspec` field

## 2. TASK-011: initialization isolation and temporary directory

- [ ] 2.1 Write the tests for a home-directory `.spiceinit` and for the temporary directory being gone after the first sample. Verify both build and fail
- [ ] 2.2 Stop until `@developer` approves the tests of 2.1 in chat, and record the approval in the `TASK-011` status log
- [ ] 2.3 Implement D1 and D2 in the worker. Verify the new tests and `WorkerDcDividerTests` pass under `headless` and `asan`

## 3. TASK-012: bounded memory and channel selection

- [ ] 3.1 Write the tests for `channels` in the protocol, the selection scenarios and bounded memory with and without `.save` lines, using a shorter run than the 60 s measurement. Verify they build and fail
- [ ] 3.2 Stop until `@developer` approves the tests of 3.1 and the edit of the existing `ControlProtocolTests` literals to version 2, and record both approvals in the `TASK-012` status log
- [ ] 3.3 Implement protocol version 2 with `channels` (D4, D9). Verify `ControlProtocolTests` and `ControlChannelTests` pass under `headless` and `tsan`
- [ ] 3.4 Implement `.save none` and the channel filter in the worker, and the channel list in `SimClient` (D3, D4). Verify the new tests and every `WallClock` suite pass under `headless`
- [ ] 3.5 Run `WallClockMeasurementTests` and verify the memory at 60 s is within 10 % of its value at 10 s for a netlist without `.save none`

## 4. TASK-013: step limit after an input change

- [ ] 4.1 Write the tests for samples inside the ramp and for the RC response in *Accurate* mode. Verify they build and fail
- [ ] 4.2 Stop until `@developer` approves the tests of 4.1 in chat, and record the approval in the `TASK-013` status log
- [ ] 4.3 Register `GetSyncData` in live mode and apply the ramp limit (D5). Verify the new tests and `SimIpcIntegrationTests` pass under `headless` and `asan`

## 5. TASK-014: Real-time mode

- [ ] 5.1 Write the tests for `mode` in the protocol, the adaptive limit with a simulated clock (no ngspice, so it runs under `tsan`), both modes on the reference ladder (amplitude at `out` and at the internal node `t3`), a saturated run, the RC response in *Real-time* mode and the speed after a failure. Verify that those of new behavior build and fail; the speed after a failure already works, so verify it fails under a targeted mutation
- [ ] 5.2 Stop until `@developer` approves the tests of 5.1 and the addition of `mode` to the existing `start` literals, and record both approvals in the `TASK-014` status log
- [ ] 5.3 Add `mode` to the protocol and to `SimClient` (D9). Verify `ControlProtocolTests` passes under `headless` and `tsan`
- [ ] 5.4 Implement the adaptive limit and the relaxed tolerance (D6). Verify the new tests pass under `headless` and `asan`, and the limit logic under `tsan`
- [ ] 5.5 Measure 200 and 300 sections, with and without `set_input`, and record speed and the amplitude error at `out` and `t3` in the `TASK-014` status log

## 6. Integration checks

- [ ] 6.1 Verify the full suites pass under `headless` and `asan`, and under `tsan` with `ngspice` excluded
- [ ] 6.2 Replace every task id in the Traceability table of `design.md` with the tests that were written, and verify that each requirement of `specs/sim/spec.md` names at least one existing test

## Workflow follow-up

- `TASK-008` delivers the spike report in `docs/sim/` and this proposal; its card tracks both.
- Each task gets its own branch from `develop`, pull request and audit by `@antigravity`.
- Archive the change after `@developer` approves the result of the four tasks. Archiving creates `openspec/specs/sim/spec.md`.
