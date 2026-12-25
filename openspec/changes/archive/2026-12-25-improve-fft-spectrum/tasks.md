# Tasks

Groups 1 to 5 belong to `@claude` and group 6 to `@antigravity`. Every "stop" waits for the approval of `@developer` in chat.

## 1. Settings

- [x] 1.1 Write the tests of the `contracts` spec and of the new limits and defaults in `instruments`, add both fields to the schemas, and list the approved tests that must gain them; verify that the new tests build and fail for the expected reason
- [x] 1.2 Stop until `@developer` approves the tests of 1.1 and each change to an approved test; verify that the approval is in chat
- [x] 1.3 Implement the defaults and the validation of the factor (D6); verify that the tests of `contracts` and `instruments` pass

## 2. Calculation

- [x] 2.1 Write the tests of the `calc` spec, with sines and a square signal of uneven samples; verify that they build against empty declarations and fail for the expected reason
- [x] 2.2 Stop until `@developer` approves the tests of 2.1; verify that the approval is in chat
- [x] 2.3 Implement the sides, the power, the decibels and the limit of the peak (D4); verify that their tests pass and that the earlier tests of the spectrum pass unchanged
- [x] 2.4 Implement the anti-alias filter (D2); verify that its tests pass
- [x] 2.5 Update sections 3 and 8 of `docs/Proposal.md` with the power spectrum in Phase 1; verify that the other power analysis stays in Phase 2

## 3. Instruments and session

- [x] 3.1 Write the tests of the `instruments` and `session` specs, including the two live scenarios with ngspice; verify that they build and fail for the expected reason
- [x] 3.2 Stop until `@developer` approves the tests of 3.1; verify that the approval is in chat
- [x] 3.4 Add the filtered capture, the factor in effect and the limits (D1, D3); verify that the tests of `instruments` pass
- [x] 3.5 Use the factor in the step of a run (D3); verify that the tests of `session` and the live ones pass, also under `tsan`

## 4. Measurements

- [x] 4.1 Measure in `release` the p99 of a frame and the speed with one, two and four oscilloscopes, both channels filtered and factors of 1, 2, 4 and 8; record the figures in `design.md`, and stop and ask `@developer` if a frame exceeds 4 ms
- [x] 4.2 Measure the speed and the false tones at 200 kS/s and 1 MS/s with each factor; record the figures in `design.md`, and stop and ask `@developer` whether the factor needs a limit
- [x] 4.3 Measure the speed and the false tones in *Real-time* mode with a light circuit and with the ladder of 200 sections; record the figures in `design.md`

## 5. Verification of the domain and handoff

- [x] 5.1 Run the complete tests of `headless`, `asan`, `tsan` and `debug`; record the results
- [x] 5.2 Create the handoff note for `@antigravity` in `docs/sync/`: what is finished, the functions and queries for the panel, group 6 and the known limits; verify that each file it names exists

## 6. Panel (`@antigravity`)

- [x] 6.1 Write the tests of the `ui/instruments` spec and list the approved tests that expect a plain `dB`; verify that the new ones build and fail for the expected reason
- [x] 6.2 Stop until `@developer` approves the tests of 6.1 and each change to an approved test; verify that the approval is in chat
- [x] 6.3 Build the views, the references, the filter, the factor and the limits of the FFT tab (D7); verify that the tests of `ui` pass under `debug` and `release`
- [x] 6.4 Answer in the same note of `docs/sync/` and set it to `addressed`; verify that it lists what was done and what is left

## 7. Closing (`@claude`)

- [x] 7.1 Review the panel against the invariants of `AGENTS.md` and run the complete tests of the five presets; record the results
- [x] 7.2 Check in a real run of `zener`, with the pulse source at 1.1 kHz, both sides, both magnitudes, decibels and the filter on and off; record what was seen

## Workflow follow-up

- Archive the change on the same branch after the approval of `@developer`, so that the code and the specs go in a single pull request to `develop`.
- Set the note of `docs/sync/` to `resolved`.
