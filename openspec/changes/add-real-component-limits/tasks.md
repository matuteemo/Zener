# Tasks

`@claude` owns every task except group 6, which belongs to `@antigravity`. Everything is one card. Each group stops for the approval of its tests, as `AGENTS.md` section 4 requires.

## 1. Preparation

- [x] 1.1 Stop until `@developer` approves this change in chat, including the four points of `proposal.md`. Then create the sprint and its single card, record the approval in it, and add the line of overload warnings to section 8 of `docs/Proposal.md`; verify that the card links this change
- [x] 1.2 Check in a live run that the worker streams the current and power vectors of the diode, both bipolar transistors, both MOSFETs and the resistor; record the names in the card and stop if one is missing, because D2 and D3 depend on it
- [x] 1.3 Open the `docs/sync/` note for `@antigravity` with the work of group 6 and the queries and event that the session will offer; verify that it links the specs of `ui`

## 2. Component format

- [x] 2.1 Extend `component.json` with minimal declarations (D1, D2) and write the tests of `contracts` and of the validation in `library`; verify that they build and that the new ones fail under `headless`
- [x] 2.2 Stop until `@developer` approves the tests of 2.1, and record it in the card
- [x] 2.3 Implement the format and its validation; verify that `headless` passes and that every current descriptor still loads

## 3. Models

- [x] 3.1 Write the live tests of the LM358, the AD620, the five LEDs and the breakdowns in `tests/real_components/`, those of the shipped parts in `library`, and the changes to approved tests listed in `proposal.md`; verify that they build and that the new and changed ones fail under `headless`
- [x] 3.2 Stop until `@developer` approves the tests of 3.1, each changed value included, and record it in the card
- [x] 3.3 Replace the output stage and defaults of `op_amp` (D5); verify its tests, with the oscillator and the comparator, under `headless`
- [x] 3.4 Add `instrumentation_amplifier` (D6) and the five LEDs (D7); verify their tests under `headless`
- [x] 3.5 Add the breakdown of the four transistors (D8); verify that the tests of transistors that `proposal.md` does not list pass without changes
- [x] 3.6 Add parts, pads, limits and origins to the descriptors (D9), reading each pad from its data sheet; verify the tests of the shipped parts

## 4. Overload detection

- [x] 4.1 Write the tests of `schematic` (limits and missing parameters) and `sim` (protocol version 4, detection, averages, repeated reports, speed with 50 resistors), with stubs; verify that they build and fail under `headless`
- [x] 4.2 Stop until `@developer` approves the tests of 4.1, and record it in the card
- [x] 4.3 Return the limits from the compiler and use default values for missing parameters; verify the tests of `schematic`
- [x] 4.4 Add the limits to `start`, the evaluation at each step and the `overload` message (D3, D4); verify the tests of `sim` under `headless`, `asan` and `tsan`

## 5. Session

- [x] 5.1 Write the tests of the overload query and its event, with the astable at 5 V and 9 V, the coil and the resistor in live mode; verify that they build and fail under `headless`
- [x] 5.2 Stop until `@developer` approves the tests of 5.1, and record it in the card
- [x] 5.3 Implement the query and the event; verify the tests under `headless` and `tsan`

## 6. Interface (`@antigravity`)

- [x] 6.1 Write the tests of the symbols, panel entries, labels, part data and overload marks, with the changes to `ShippedComponentCanvasTests` and `ComponentMenuTests`; verify that they build and fail under `debug`
- [x] 6.2 Stop until `@developer` approves the tests of 6.1, and record it in the card
- [x] 6.3 Implement them; verify that `debug` passes and that `@claude` finds no violation of the module boundaries

## 7. Integration

- [ ] 7.1 Run the presets `debug`, `release`, `headless`, `asan` and `tsan`, and build by hand in `zener` an overloaded resistor, a coil without a diode, an LM358 at 12 V and an AD620 with a bridge; record the results in the card
- [ ] 7.2 Open the pull request to `develop` and leave the audit note in `docs/sync/`; verify that the note links the pull request

## Workflow follow-up

- Archive the change and close the card after the audit and the approval of `@developer`.
