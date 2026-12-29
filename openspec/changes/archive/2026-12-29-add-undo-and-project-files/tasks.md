# Tasks

Groups 1 to 4 belong to `@claude`. Group 5 belongs to `@antigravity` and is requested through `docs/sync/`. Only critical tests are written, and each new one has to fail before the code exists.

## 1. Formats (`contracts`)

- [x] 1.1 Write the test of the readable text and see it fail in `headless`
- [x] 1.2 Stop until `@developer` approves the tests of 1.1
- [x] 1.3 Add the commands to `commands.json`, create `project.json` in `specs/schemas/`, register it in the generator and indent the printed text, and verify that all the tests of `contracts` pass

## 2. Rebuilt circuit (`schematic`)

- [x] 2.1 Write the tests of the circuit rebuilt from its saved form and of the components that no longer match, and see them fail in `headless`
- [x] 2.2 Stop until `@developer` approves the tests of 2.1, the one of the default values included
- [x] 2.3 Rebuild a circuit by replaying its elements, and verify that all the tests of `schematic` pass

## 3. History (`session`)

- [x] 3.1 Write the tests of `session/history`, with the query `project()` and its event declared, and see them fail in `headless`
- [x] 3.2 Stop until `@developer` approves the tests of 3.1
- [x] 3.3 Keep the steps, execute `undo` and `redo`, merge the settings of an instrument and restore the positions, and verify that all the tests of `session` pass
- [x] 3.4 Remove the step of the settings that return to their value, after the audit, with its test seen red and approved by `@developer`

## 4. Project files (`contracts`, `session`)

- [x] 4.1 Write the tests of `session/project-files` on temporary folders, with the port `IProjectStore` and the third argument of `Session` in the fixtures of `proposal.md` point 6, and see them fail in `headless`
- [x] 4.2 Stop until `@developer` approves the tests of 4.1
- [x] 4.3 Implement the storage with atomic writes and the lock, and verify that its tests pass, the one of the killed process included
- [x] 4.4 Execute `new_project`, `open_project` and `save_project`, reject the saves over files changed outside, report unsaved changes and take the circuit at startup, and verify that all the tests of `headless` pass

## 5. Window (`ui`, `apps/zener`)

- [x] 5.1 Write the tests of `ui/project` and see them fail in `debug`
- [x] 5.2 Stop until `@developer` approves the tests of 5.1
- [x] 5.3 Add the controls with their icons and shortcuts, the title, the dialogs, the recent projects and the questions about unsaved changes and changes made outside, and verify that all the tests of `debug` pass
- [x] 5.4 Inject the storage in `apps/zener`, take the circuit of `--circuit` as the initial state, and verify that `zener` starts without a mark of unsaved changes and closes without a question
- [x] 5.5 Add the new shortcuts to the help window, and verify that they are shown

## 6. Integration

- [x] 6.1 Run the five presets and verify that every test passes
- [x] 6.2 In the window of `zener`, save the 100 Hz band-pass filter, close, open it and run it, and verify that the circuit is the same and its gain at 100 Hz does not change
- [x] 6.3 With that project open and changed in the window, change its files with `git checkout`, and verify that *Save* asks and that loading, replacing and cancelling do what they say
- [x] 6.4 Review the boundaries of group 5 and request the audit of groups 1 to 4 in `docs/sync/`, and verify that no finding stays open

## Workflow follow-up

- Archive the change and close its card in the pull request of the implementation, before the merge.
- When archiving, link the new sections from `openspec/specs/session/spec.md` and `openspec/specs/ui/spec.md`.
