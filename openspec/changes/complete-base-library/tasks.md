# Tasks

All tasks belong to one card, `TASK-024`, owned by `@claude`.

## 1. Specification

- [x] 1.1 Stop until `@developer` approves this change in chat, including the points of `proposal.md`. Then create sprint 03 and the card `TASK-024`, and record the approval in it

## 2. Tests

- [x] 2.1 Add `set_wiper` and `wiper` to the schemas with minimal declarations and stubs, and write the tests of `contracts`, `library`, `schematic` and `session`, including the one line of `NetlistCompilerTests`; verify that they build and that the new ones fail under `headless`
- [x] 2.2 Write the live circuits of the `library`, `schematic` and `session` specs in `tests/real_components/` (filter, rectifier, ideal and real semiconductors, both oscillators, op-amp with its bandwidth and slew rate, coil, potentiometer); verify that they build and fail under `headless`
- [x] 2.3 Write the tests of `ui` (symbols, menus, push button, potentiometer, labels); verify that they build and fail under `debug`
- [x] 2.4 Stop until `@developer` approves the tests in chat, and record the approval in `TASK-024`

## 3. Implementation

- [x] 3.1 Add the twelve descriptors, the power-on of `dc_source`, the validation of `wiper`, the Gear option and `set_wiper` in the session (D1 to D5); verify that `headless`, `asan` and `tsan` pass without changing approved tests
- [x] 3.2 Add the symbols, menus, gestures and labels (D6 and D7); verify that `debug` and `release` pass without changing approved tests
- [x] 3.3 Move the text of a reference and edit it in the parameter dialog (D8), without tests on `@developer` order; verify it in the real window

## 4. Verification

- [x] 4.1 Run the five presets completely, and build a rectifier, an astable and an op-amp stage by hand in `zener`; record the results in `TASK-024`
- [ ] 4.2 Open the pull request to `develop` and leave the audit note for `@antigravity` in `docs/sync/`; verify that the note links the pull request

## Workflow follow-up

- Archive the change and close `TASK-024` after the audit and the approval of `@developer`
