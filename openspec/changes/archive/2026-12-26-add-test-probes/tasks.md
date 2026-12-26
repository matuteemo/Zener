# Tasks

`@claude` owns every task except groups 5 and 6, which belong to `@antigravity`. Everything is one card. Each group stops for the approval of its tests, as `AGENTS.md` section 4 requires.

## 1. Preparation

- [x] 1.1 Stop until `@developer` approves this change in chat, including the four points of `proposal.md`. Then create the sprint and its single card and record the approval in it; verify that the card links this change
- [x] 1.2 Move voltage and current probes to the MVP in sections 3 and 8 of `docs/Proposal.md`; verify that both sections agree and that Phase 2 no longer lists them
- [x] 1.3 Open the `docs/sync/` note for `@antigravity` with the reason for the edit of `docs/Proposal.md`, the work of groups 5 and 6 and the commands and nets that they can use; verify that it links the specs of `ui`

## 2. Formats

- [x] 2.1 Add the probes, the three commands and `probe_id` to the schemas (D2, D3, D4) with the minimal declarations to build, and write the tests of `contracts`; verify that they build and that the new ones fail under `headless`
- [x] 2.2 Stop until `@developer` approves the tests of 2.1, and record it in the card
- [x] 2.3 Complete the formats; verify that `headless` passes and that the sample circuit still loads

## 3. Schematic

- [x] 3.1 Write the tests of placement, names, nets, netlist, movement and deletion, with stubs; verify that they build and fail under `headless`
- [x] 3.2 Stop until `@developer` approves the tests of 3.1, and record it in the card
- [x] 3.3 Implement placement, names and deletion (D2, D3, D9); verify their tests
- [x] 3.4 Implement the net of a probe (D5); verify its tests and that no test of the netlist changes
- [x] 3.5 Implement the probes that follow (D6), in a file of their own; verify their tests

## 4. Session and instruments

- [x] 4.1 Write the tests of the probe as a source, the rejected settings, the loose probe, the commands during a run and the capture of one channel that starts again, in live mode where the scenario needs it; verify that they build and fail under `headless`
- [x] 4.2 Stop until `@developer` approves the tests of 4.1, and record it in the card
- [x] 4.3 Implement the source with its sign and its three results (D7); verify their tests
- [x] 4.4 Implement the commands during a run and the new capture (D8); verify their tests under `headless`, `asan` and `tsan`

## 5. Canvas and window (`@antigravity`)

- [x] 5.1 Write the tests of the probe controls, placement, selection, movement, display, label and the window during a run; verify that they build and fail under `debug`
- [x] 5.2 Stop until `@developer` approves the tests of 5.1, and record it in the card
- [x] 5.3 Implement them and add the probes to the help text; verify that `debug` passes and that `@claude` finds no violation of the module boundaries

## 6. Instrument panels (`@antigravity`)

- [x] 6.1 Write the tests of the source list and change the approved ones that `proposal.md` lists; verify that they build and that the new and changed ones fail under `debug`
- [x] 6.2 Stop until `@developer` approves the tests of 6.1, each changed value included, and record it in the card
- [x] 6.3 Implement the list; verify that `debug` passes and that the main graph keeps its complete list

## 7. Integration

- [x] 7.1 Run the presets `debug`, `release`, `headless`, `asan` and `tsan`, and in `zener` read an RC circuit with one probe of each kind, move both during the run and check the oscilloscope and the multimeter; record the results in the card
- [x] 7.2 Open the pull request to `develop` and leave the audit note in `docs/sync/`; verify that the note links the pull request

## Workflow follow-up

- Archive the change and close the card after the audit and the approval of `@developer`.
