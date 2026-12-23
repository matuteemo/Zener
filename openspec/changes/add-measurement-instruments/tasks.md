# Tasks

One card, `TASK-025`. `@claude` owns groups 1 to 5, `@antigravity` owns group 6 and what follows it, and both use this branch.

## 1. Approval

- [x] 1.1 Stop until `@developer` approves this change in chat, including the points of `proposal.md`. Then create the sprint and the card `TASK-025`, and record the approval in it
- [x] 1.2 Update sections 3, 4.3 and 8 of `docs/Proposal.md` (FFT, frequency and period in Phase 1, and the dependencies of `instruments`); verify that no other section contradicts them

## 2. Tests of the domain

- [x] 2.1 Extend the generator with enumerations of texts and the schemas with the settings, commands and descriptor fields (D3, D8), with minimal declarations and stubs; write the tests of `contracts`, `calc` and `instruments`; verify that they build and that the new ones fail under `headless`
- [x] 2.2 Write the tests of `library`, `schematic`, `sim` and `session`, with the new functions in `FakeSimulator` and `FakeSession`; verify that they build and that the new ones fail under `headless`
- [x] 2.3 Write the live tests of the `library`, `instruments` and `session` specs in `tests/real_components/`; verify that they build and fail under `headless`
- [x] 2.4 Stop until `@developer` approves the tests in chat, and record the approval in `TASK-025`

## 3. Calculations and stream

- [x] 3.1 Implement `modules/calc` (D5 to D7); verify that `CalcTests` passes
- [x] 3.2 Implement the two rates, `set_full_channels`, protocol version 3 and the larger ring (D4); verify that the tests of `sim` pass, with the earlier assertions unchanged

## 4. Instruments and session

- [x] 4.1 Add both descriptors, the pins that can stay unconnected and the maximum step (D2, D3, D5); verify that the tests of `library` and `schematic` pass
- [x] 4.2 Implement `modules/instruments` (D5, D6, D9); verify that `InstrumentsTests` passes
- [x] 4.3 Implement the commands, events and queries of the session (D8); verify that its tests and the live ones pass
- [x] 4.4 Implement the spectrum thread and its load limit (D7); verify that its tests pass, also under `tsan`

## 5. Verification of the domain and handoff

- [x] 5.1 Run `headless`, `asan` and `tsan` completely, and `debug`; record the results, and the UI tests that fail only because the two components have no symbol or menu yet
- [x] 5.2 Measure in `Release` the speed and the p99 of a frame with 100 and 200 resistors, and with one, two and four instruments, with spectra of 65 536 and 262 144 points; measure also the copy of the samples and the load of the spectrum thread; record the figures in `design.md`, and stop and ask `@developer` if a frame exceeds 4 ms
- [x] 5.3 Create the handoff note for `@antigravity` in `docs/sync/`: what is finished, the queries and commands that the interface uses, what is left (group 6), known limits, and the agreement that `@antigravity` finishes the work and fixes what it finds directly; verify that each file it names exists

## 6. Interface (`@antigravity`)

- [ ] 6.1 Write the tests of the `ui` spec and stop until `@developer` approves them in chat
- [ ] 6.2 Add the symbols, the menu *Instruments* and the reference prefixes; verify that the tests that go through every shipped component pass
- [ ] 6.3 Build the oscilloscope panel with its cursors and spectrum, and the multimeter panel; verify that the tests of `ui` pass under `debug` and `release`
- [ ] 6.4 Review the domain part, fix directly whatever is wrong and finish what is missing; verify that the five presets pass
- [ ] 6.5 Answer in the same note of `docs/sync/` with what was done and what is left for `@claude`, and set it to `addressed`

## 7. Closing (`@claude`)

- [ ] 7.1 Do what the answer leaves pending; verify it with the five presets and a real run of `zener` with an amplifier, both instruments and a resistance measurement
- [ ] 7.2 Open the pull request to `develop` and set the note to `resolved`; verify that the card links the pull request

## Workflow follow-up

- Archive the change and close `TASK-025` after the approval of `@developer`
