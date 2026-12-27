# Tasks

Groups 1 and 2 belong to `@claude`. Group 3 belongs to `@antigravity` and is requested through `docs/sync/`.

## 1. Ground in the descriptor (`contracts`, `schematic`)

- [x] 1.1 Write the tests of the field `provides_ground` and of the modified ground rule, with the field in `specs/schemas/component.json`, and see the ones of the rule fail in `headless`
- [x] 1.2 Stop until `@developer` approves the tests of 1.1
- [x] 1.3 Accept in the netlist compiler a circuit with a component that provides the ground, and verify that all the tests of `contracts` and `schematic` pass

## 2. Supplies (`library`)

- [x] 2.1 Write the tests of `dc_supply` and `ac_supply`: the descriptors in the shipped library and the simulated scenarios of the spec with `ngspice`, one of them without a ground component. See them fail in `headless`
- [x] 2.2 Stop until `@developer` approves the tests of 2.1
- [x] 2.3 Add `assets/library/dc_supply.json` and `assets/library/ac_supply.json`, and verify that all the tests of `headless` pass

## 3. Interface (`ui`)

- [x] 3.1 Write the tests of the symbols, the value text and the entries of the library panel, with the changed assertions of `proposal.md` point 3, and see them fail in `debug`
- [x] 3.2 Stop until `@developer` approves the tests of 3.1
- [x] 3.3 Draw the two symbols and the value text, add both entries to the *Sources* category, and verify that all the tests of `debug` pass
- [x] 3.4 Write the test of the upright marks, see it fail in `debug`, and stop until `@developer` approves it
- [x] 3.5 Keep the line over three dots and the sine wave upright in every rotation, and verify that all the tests of `debug` pass

## 4. Integration

- [x] 4.1 Run the five presets and verify that every test passes
- [x] 4.2 Build the 100 Hz band-pass filter in the window of `zener` with two DC supplies and one AC supply, without a ground wire for them, and verify that its gain at 100 Hz is within 1 % of the same circuit with two-pin sources
- [x] 4.3 Review the boundaries of group 3 and request the audit of groups 1 and 2 in `docs/sync/`, and verify that no finding stays open

## Workflow follow-up

- Archive the change and close its card in the pull request of the implementation, before the merge.
