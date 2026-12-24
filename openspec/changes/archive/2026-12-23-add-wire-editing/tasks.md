# Tasks

Decisions D1 to D5 are in `design.md`. `@developer` waived new automated tests for this change on 2026-12-23, so there are no test tasks and no stop to approve them. The branch is `feat/add-wire-editing`.

## 1. Approval

- [x] 1.1 Stop until `@developer` approves this change in chat, including the edit of `SampleFormats.hpp` and the work of Claude in `modules/ui`

## 2. Command and circuit

- [x] 2.1 Add `MoveWireEnd` to `specs/schemas/commands.json` (D1), and update the count and the samples in `modules/contracts/tests/SampleFormats.hpp`. Verify that the existing `contracts` tests pass under `headless`
- [x] 2.2 Move one end of a wire in `modules/schematic` with the route of D2. Verify that the existing `schematic` tests pass under `headless`
- [x] 2.3 Execute the command in `modules/session` with the rejections of its spec. Verify that the existing `session` tests pass under `headless`

## 3. Canvas

- [x] 3.1 Select a wire with a plain click and move it by dragging (D3). Verify that the existing `ui` tests pass under `debug`
- [x] 3.2 Drag one end of the only selected wire, with its preview (D3, D4). Verify that the existing `ui` tests pass under `debug`
- [x] 3.3 Update the help text in `MainWindow.cpp` and accept the command in `tests/manual/wiring_window`. Verify that both programs build and that the help names the new gestures
- [x] 3.4 Mark the connected terminals (D5), and set `EndOnASinglePin` to expect a dot, approved by `@developer` on 2026-12-23. Verify that the existing `ui` tests pass under `debug` and `release`, and look at a drawn circuit

## 4. Integration checks

- [x] 4.1 Verify that the full suites pass under `headless`, `asan`, `debug` and `release`, and under `tsan` with its usual exclusions
- [ ] 4.2 `@developer` checks by hand in `zener`: select and delete a wire, move it whole, detach each end, drop an end on another pin, detach one of two wires that share a pin, cancel with `Escape`, drag straight down and in line, and tell terminals, wires and junctions apart. Verify each result against the scenarios of `specs/`
- [x] 4.3 Open the pull request to `develop`. `@developer` decided on 2026-12-23 that this change has no audit

## Workflow follow-up

- Archive the change after `@developer` approves the result.
