# Proposal

## Why

A mistake on the canvas cannot be reverted, and a circuit is lost when the window closes. Both are part of Phase 1, and until they exist nobody can do real work in Zener.

## What Changes

* **Undo and redo.** One history in the session for every change of the circuit: components, wires, probes, names, values and settings of the instruments. *Clear* is reverted in one step.
* **Project folder.** A project is a folder, as `docs/Proposal.md` defines it, with two files in readable JSON: `schematic.json`, with the circuit, and `project.json`, with the version of the format and the positions of the switches and the potentiometers.
* **New, open, save and save as.** Four actions in the window, with their shortcuts. *New* starts an empty project without a folder. Opening checks the whole project first: if something is wrong, the current one stays as it was.
* **Recent projects.** The window lists the last 10 projects that were opened or saved, and opens them with one click.
* **Files changed outside Zener.** If something else changed the files of the open project, for example `git checkout`, saving does not overwrite them. The window asks whether to load them, replace them or cancel.
* **Unsaved changes.** The title shows the project and a mark when it has changes. Closing the window, starting a new project or opening another one asks whether to save them.
* **Project lock.** A project that is open in one Zener cannot be opened in another, so neither overwrites the work of the other.

**Out of scope:**

* Templates and file associations.
* Merging the changes made outside with those of the window, and warning about them before saving.
* Autosave and crash recovery, which belong to Phase 2.
* Grouping several commands in one step and the origin of each step (user or agent). Today each gesture sends one command, and the first client that needs both is the MCP server.
* A copy of the components inside the project.
* Converting the sample circuits, which stay as lists of commands.

**Points for `@developer` to approve:**

1. **What enters the history.** The changes of the circuit do. The simulation controls, the switches and the wipers do not: they are operated, not edited. Consecutive changes of the settings of the same instrument count as one step, so that turning a knob does not fill the history. It keeps the last 100 steps.
2. **Undo during a run.** Undo and redo are rejected while the simulation is running or paused, like the edits of the circuit. A probe moved during a run is undone after *Stop*.
3. **Positions are saved.** A switch or a wiper that moves leaves the project with unsaved changes, because its position is in the project.
4. **Save as never overwrites another project.** If the chosen folder exists and is not empty, the command is rejected and the user chooses another name.
5. **Components that changed.** A project whose components do not exist in the library, or have other pins there, is not opened, and the error names the component. The alternative is opening it with loose wires.
6. **Approved tests that change.** `Session` receives the storage as a third argument, so its construction changes in `SessionFixture.hpp`, in the five `Live*Tests.cpp` of `session`, in `LiveWindowTests.cpp` and in `SensorCostMeasurementTests.cpp`. `FakeSession.hpp` gets one more query. No assertion changes.
7. **Changes outside Zener.** They are detected when saving, by comparing the content of the files with the one last read or written. Loading them discards the unsaved changes of the window; *Save as* in another folder keeps both.
8. **Ownership (`AGENTS.md` section 1).** `@claude` does the formats, `schematic` and `session`. `@antigravity` does `ui` and `apps/zener`, requested through `docs/sync/`.

## Capabilities

### New Capabilities

- `session/history`: undo and redo of the changes of the circuit.
- `session/project-files`: starting, opening, saving and locking a project, its unsaved changes and those made outside.
- `ui/project`: the actions, the recent projects, the title and the questions before losing work in the window.

They are sections of `session` and `ui`, as `ui/canvas` already is, because `session/spec.md` is near the limit of 500 lines.

### Modified Capabilities

- `contracts`: the commands of the history and the project, and the format of `project.json`.
- `schematic`: a circuit rebuilt from its saved form.

## Impact

* **Code:** `specs/schemas/`, `modules/{contracts,schematic,session,ui}` and `apps/zener`. `sim`, `instruments`, `calc` and `library` do not change.
* **Formats:** five new commands and the new `project.json`. `schematic.json` is the circuit format that already exists, without changes. From now on, a change to either format has to consider the projects already saved.
* **Dependencies:** none.
