# Tasks

Acceptance criteria and audit checklist live in `docs/backlog/tasks/TASK-005-interactive-external-sources.md`; this list only orders the work. Decisions D1 to D8 are in `design.md`.

## 1. Tests first

- [x] 1.1 Write `tests/reference_circuits/switched_led_potentiometer.cir` and verify every element, model, `.temp` and `.tran` line matches D6
- [x] 1.2 Add empty stubs only: `src/worker/ExternalSourceRegistry.hpp` with the D2 interface and constant-zero bodies, `src/worker/InputSchedule.{hpp,cpp}` that loads nothing, and the CMake wiring for both test executables of D8 (`ngspice` label on one, no label and no `sim_worker` link on the other). Verify `cmake --build --preset headless` succeeds
- [x] 1.3 Write `modules/sim/tests/InteractiveExternalSourceRegistryTests.cpp` (concurrent use and ramp shape, D8) and verify it builds and fails against the stub
- [x] 1.4 Write `modules/sim/tests/InteractiveExternalSourceTests.cpp` (stress, open switch, accuracy, invalid schedule, D8) and verify it builds and fails against the stub
- [x] 1.5 Verify `ctest --preset headless -N -R InteractiveExternalSource` lists both executables, and `ctest --preset tsan -N -R InteractiveExternalSource` lists only the registry tests

## 2. Approval stop

- [x] 2.1 Stop and wait until `@developer` approves the tests of group 1 in chat (`AGENTS.md` §4). Record the approval in the `TASK-005` status log

## 3. Registry

- [x] 3.1 Implement the seqlock slots, `publish`, `valueAt`, `snapshot` and the `is_always_lock_free` checks (D2, D3). Verify `ctest --preset headless -R InteractiveExternalSourceRegistry` passes and `ctest --preset tsan -R InteractiveExternalSourceRegistry` passes with no data race reported

## 4. Schedule and worker

- [x] 4.1 Implement `InputSchedule` parsing, validation, lowercasing, stable sorting and playback (D4, D5), and link `nlohmann_json::nlohmann_json` privately to `sim_worker`. Verify it builds under `headless`
- [x] 4.2 Parse the optional `--inputs` option and update the usage text (D7). Verify `WorkerDcDividerTests` still passes unchanged
- [x] 4.3 Register `onVoltage` and `onCurrent` with `ngSpice_Init_Sync`, play the schedule in them and report sources that were never requested (D1, D5). Verify `ctest --preset headless -R InteractiveExternalSource --output-on-failure` passes

## 5. Integration checks

- [ ] 5.1 Verify the full suites pass under `headless` and `asan`, and under `tsan` with `ngspice` excluded
- [x] 5.2 Verify `grep -rn '//\|/\*'` finds no comments in the new and changed files, `ExternalSourceRegistry.hpp` includes no `ngspice` header, and every file is at most 500 lines
- [x] 5.3 Update the `TASK-005` verification command to `-R InteractiveExternalSource`, add the registry test file to its target files, and set `openspec: interactive-external-sources` in its frontmatter

## Workflow follow-up

- Update `TASK-005` status in its frontmatter, its `## Status Log` and `board.md`, with date and signature, when it moves to `in-progress` and to `audit`.
- Open a pull request from `feat/task-005-interactive-external-sources` to `develop`.
- Archive the change after `@developer` approves the audit result.
