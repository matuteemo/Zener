# Tasks

Groups 1 to 4 belong to `@claude`. Group 5 belongs to `@antigravity` and is requested through `docs/sync/`. Only critical tests are written, and each new one has to fail before the code exists.

## 1. Formats (`contracts`)

- [ ] 1.1 Write the tests of the five commands, `project.json` and the readable text, and see them fail in `headless`
- [ ] 1.2 Stop until `@developer` approves the tests of 1.1
- [ ] 1.3 Add the commands to `commands.json`, create `project.json` in `specs/schemas/`, register it in the generator and indent the printed text, and verify that all the tests of `contracts` pass

## 2. Rebuilt circuit (`schematic`)

- [ ] 2.1 Write the tests of the circuit rebuilt from its saved form and of the components that no longer match, and see them fail in `headless`
- [ ] 2.2 Stop until `@developer` approves the tests of 2.1
- [ ] 2.3 Rebuild a circuit by replaying its elements, and verify that all the tests of `schematic` pass

## 3. History (`session`)

- [ ] 3.1 Write the tests of `session/history`, with the query `project()` and its event declared, and see them fail in `headless`
- [ ] 3.2 Stop until `@developer` approves the tests of 3.1
- [ ] 3.3 Keep the steps, execute `undo` and `redo`, merge the settings of an instrument and restore the positions, and verify that all the tests of `session` pass

## 4. Project files (`contracts`, `session`)

- [ ] 4.1 Write the tests of `session/project-files` on temporary folders, with the port `IProjectStore` and the third argument of `Session` in the fixtures of `proposal.md` point 6, and see them fail in `headless`
- [ ] 4.2 Stop until `@developer` approves the tests of 4.1
- [ ] 4.3 Implement the storage with atomic writes and the lock, and verify that its tests pass, the one of the killed process included
- [ ] 4.4 Execute `new_project`, `open_project` and `save_project`, reject the saves over files changed outside, report unsaved changes and take the circuit at startup, and verify that all the tests of `headless` pass

## 5. Window (`ui`, `apps/zener`)

- [ ] 5.1 Write the tests of `ui/project` and see them fail in `debug`
- [ ] 5.2 Stop until `@developer` approves the tests of 5.1
- [ ] 5.3 Add the controls with their icons and shortcuts, the title, the dialogs, the recent projects and the questions about unsaved changes and changes made outside, and verify that all the tests of `debug` pass
- [ ] 5.4 Inject the storage in `apps/zener`, take the circuit of `--circuit` as the initial state, and verify that `zener` starts without a mark of unsaved changes and closes without a question
- [ ] 5.5 Add the new shortcuts to the help window, and verify that they are shown

## 6. Integration

- [ ] 6.1 Run the five presets and verify that every test passes
- [ ] 6.2 In the window of `zener`, save the 100 Hz band-pass filter, close, open it and run it, and verify that the circuit is the same and its gain at 100 Hz does not change
- [ ] 6.3 With that project open and changed in the window, change its files with `git checkout`, and verify that *Save* asks and that loading, replacing and cancelling do what they say
- [ ] 6.4 Review the boundaries of group 5 and request the audit of groups 1 to 4 in `docs/sync/`, and verify that no finding stays open

## Workflow follow-up

- Archive the change and close its card in the pull request of the implementation, before the merge.
- When archiving, link the new sections from `openspec/specs/session/spec.md` and `openspec/specs/ui/spec.md`.
