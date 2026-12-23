# Tasks

Scope, acceptance criteria and audit checklists live in the backlog cards `TASK-015` to `TASK-021`; this list only orders the work. Decisions D1 to D17 are in `design.md`.

## 1. Backlog

- [x] 1.1 Create the cards `TASK-015` to `TASK-020` from `docs/backlog/templates/task.md`, one for each of groups 2 to 7, in `docs/backlog/tasks/sprint-02-ui-first-slice/`, and list them on the Sprint 02 board. Verify each card links this change in its `openspec` field

## 2. TASK-015: Qt build

- [x] 2.1 List the system packages that `qtbase` needs, from the vcpkg recipes, and ask `@developer` to install them. Verify `pkg-config` finds each library
- [x] 2.2 Add the `ui` feature and the CMake option, enable them in `debug` and `release`, and write `QtSmokeTests` and `QtDisplaySmokeTests` (D11) without selecting any platform plugin. Verify Qt builds, and that both tests run and fail
- [x] 2.3 Stop until `@developer` approves the tests of 2.2 in chat, and record the approval in the `TASK-015` status log
- [x] 2.4 Import the `wayland` and `offscreen` plugins, and run `QtSmokeTests` on `offscreen` with no display. Verify both tests pass under `debug` and `release`, and that no Qt file appears in the `CMakeCache.txt` of `headless`, `asan` and `tsan`

## 3. TASK-016: contracts and generator

- [x] 3.1 Write the three schemas (D1, D3, D4). Verify they are valid JSON Schema Draft-07
- [x] 3.2 Add `json-schema-validator` and write `ContractsConformanceTests` and `ContractsJsonTests`, with a test that the generator rejects an unsupported keyword. Verify they build and fail
- [x] 3.3 Stop until `@developer` approves the schemas of 3.1 and the tests of 3.2 in chat, and record both approvals in the `TASK-016` status log
- [x] 3.4 Implement the generator (D2), the module and its CMake rule. Verify the tests pass under `headless`, `asan` and `tsan`, and that changing a schema regenerates the code

## 4. TASK-017: library

- [x] 4.1 Write `ContractsPlaceholderTests`, `ComponentLibraryTests` and `LightOutputTests`. Verify they build and fail
- [x] 4.2 Stop until `@developer` approves the tests of 4.1 in chat, and record the approval in the `TASK-017` status log
- [x] 4.3 Implement the placeholder function in `contracts`, then loading, resolution and light output, and write the five descriptors in `assets/library/` (D4, D12). Verify the tests pass under `headless`, `asan` and `tsan`

## 5. TASK-018: schematic and netlist

- [x] 5.1 Write `SchematicTests`, `ConnectivityTests` and `NetlistCompilerTests`; the LED current of the sample circuit is checked in 7.1. Verify they build and fail
- [x] 5.2 Stop until `@developer` approves the tests of 5.1 in chat, and record the approval in the `TASK-018` status log
- [x] 5.3 Implement the circuit model, connectivity (D6) and the compiler (D5). Verify the tests pass under `headless`, `asan` and `tsan`

## 6. TASK-019: simulator adapter

- [x] 6.1 Write `SpiceSimulatorTests`: full cycle, state right after a pause, input change, latest value by channel name, latest current by source name, killed worker, new start after a failure, natural end of a run, missing worker executable, stop with a suspended worker and with an empty error, and destruction with a suspended and with a healthy worker. Verify they build and fail
- [x] 6.2 Stop until `@developer` approves the tests of 6.1 in chat, and record the approval in the `TASK-019` status log
- [x] 6.3 Implement `SpiceSimulator` (D7, D9). Verify the tests pass under `headless` and `asan`

## 7. TASK-020: session

- [x] 7.1 Write `SessionTests` with a fake simulator and `LiveCircuitTests` with the real worker, the shipped library and the sample circuit, and the case of `UnknownElement` in `CircuitEditingTests` (D15, D16). Verify they build and fail
- [x] 7.2 Stop until `@developer` approves the tests of 7.1 in chat, and record the approval in the `TASK-020` status log
- [x] 7.3 Move the text comparison to `contracts` and add `UnknownElement` (D16), implement `ISession` and `Session` (D8, D13, D15) and write the sample circuit (D10, D12). Verify that a file that links only `session` cannot include a header of `schematic`, `library` or `sim`, and that both suites pass under `headless` and `asan`, and `SessionTests` under `tsan`
- [x] 7.4 Repeat the measurements of D17 through `Session`, record the results in `design.md` and stop if one misses its limit, so `@developer` decides

## 8. Integration checks

- [ ] 8.1 Run the full suites of `headless`, `asan`, `tsan`, `debug` and `release` and verify all pass
- [ ] 8.2 Replace the suite names in the traceability table of `design.md` with the final ones, and verify every scenario of the five specs has a test

## 9. TASK-021: wiring window

It runs right after group 5. Its number is the last one so that the other groups keep theirs.

- [x] 9.1 Agree with `@antigravity`, in a sync note, how the canvas of D14 fits its `zener-ui` change, and write the delta spec of `ui` for it. Verify `openspec validate add-session-core --strict` passes, and stop until `@developer` approves the spec
- [x] 9.2 Write `WiringCanvasTests`. Verify they build and fail
- [x] 9.3 Stop until `@developer` approves the tests of 9.2 in chat, and record the approval in the `TASK-021` status log
- [x] 9.4 Move the struct of the nets to `contracts` (D6) without changing the tests of `TASK-018`, and implement the canvas and the program of D14. Verify the tests pass under `debug` and `release`, and that `headless` still builds without Qt
- [x] 9.5 Change the test of a click on another wire, which `@developer` allowed after trying the window, and write the tests of selection, zoom, movement and net colors. Verify they fail
- [x] 9.6 Stop until `@developer` approves the tests of 9.5 in chat, and record the approval in the `TASK-021` status log
- [x] 9.7 Implement them and separate the arrows of the LED symbol. Verify the tests pass under `debug` and `release`
- [x] 9.8 `@developer` tries the wiring by hand with the list of the `TASK-021` card and approves it

## Workflow follow-up

- `@antigravity` proposes the change for `zener-ui` and `apps/zener`, with its own cards, once `proposal.md` is approved. Its code needs `TASK-015`, `TASK-016` and the `ISession` header; the final wiring needs `TASK-020`.
- Groups 2 and 3 are independent. Groups 4 and 6 need group 3, group 5 also needs group 4 for the placeholder function, group 7 needs 4, 5 and 6, and group 9 needs 2 and 5.
- Each task gets its own branch from `develop`, pull request and audit by `@antigravity`.
- Archive the change after `@developer` approves the result of the seven tasks.
