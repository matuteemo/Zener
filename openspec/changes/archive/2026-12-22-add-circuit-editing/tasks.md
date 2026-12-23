# Tasks

All of them belong to `TASK-022`, except group 5.

## 1. Specification

- [x] 1.1 Stop until `@developer` approves this change in chat, and record it in the `TASK-022` status log

## 2. Tests

- [x] 2.1 Add the three commands and `positive` to the schemas, extend the generator with its own tests if it does not support a list of UUIDs, and write the new cases of `contracts` and `library`
- [x] 2.2 Write `CircuitEditingTests` and `RealComponentTests` against stubs
- [x] 2.3 Write `WiringCanvasEditingTests` and `ParameterDialogTests` against stubs. Verify that all the new tests build and fail
- [x] 2.4 Stop until `@developer` approves the tests in chat, and record the approval in the `TASK-022` status log

## 3. Implementation

- [x] 3.1 Implement the editing of `schematic` (D1 to D3, D5) and the parameters of the shipped library (D4, D6). Verify the tests pass under `headless`, `asan` and `tsan`
- [x] 3.2 Implement the gestures and the dialog (D7, D8), and join them in the wiring window. Verify the tests pass under `debug` and `release`

## 4. Manual test

- [x] 4.1 `@developer` moves, deletes and edits components in the wiring window and approves the result

## 5. TASK-020: session

- [x] 5.1 Add the `session` requirement of this change to the tests and the code of `TASK-020`
