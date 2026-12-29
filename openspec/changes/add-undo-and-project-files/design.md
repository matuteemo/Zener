# Design

## Context

See `proposal.md` for the motivation. The current state that shapes the approach:

* `Schematic` holds the circuit as one value, `contracts::Circuit`, with equality and a generated JSON format.
* In `SessionContent.cpp`, every edit goes through `change()`, which already copies the circuit to compare it. The settings of the instruments go through `configure()`.
* The positions of the switches and the wipers are in the session, not in the circuit, and are forgotten when their component is deleted.
* `ISession` has one implementation and one mock. `zener` loads its first circuit by executing a list of commands.

## Goals / Non-Goals

**Goals:**

* One way to restore a circuit, for the history and for the files.
* No rule of the circuit written twice.

**Non-Goals:**

* A history that survives closing the project.
* Migration between versions of the format. There is only one.

## Decisions

### D1. The history keeps whole circuits
Each step keeps the circuit and the positions before the change. `undo` moves the current state to the redo list and restores the step; `redo` does the opposite. `change()` and `configure()` are the only two places that add steps.

A circuit takes some hundreds of bytes for each element, so 100 steps of 500 elements are in the order of tens of megabytes at most.

*Alternative:* an inverse for each command. Rejected: deleting or moving also changes wires, probes and sources of channels, so each inverse would need its own logic and tests.

### D2. Positions are restored only for components that come back
After a restore, a component that was already there keeps its current position, and one that comes back takes the one of the step. Undoing a movement therefore never operates a switch.

### D3. Settings of an instrument are merged
`configure()` adds no step when the last one is a configuration of the same instrument and nothing was undone since. The first step already has the settings before all of them. When the settings return to those of that step, the step is removed, because its `undo` would do nothing. The settings are compared, not the circuits: an instrument without settings uses the default ones.

*Alternative:* settings outside the history. Rejected: undoing a deletion would not bring back the sources of the channels that it removed.

### D4. Commands and one query
`undo`, `redo`, `new_project`, `open_project` and `save_project` are commands in `commands.json`, so the MCP server will have them without more work. `ISession` gets one query, `project()`, with `path`, `modified`, `canUndo` and `canRedo`, and one event, `ProjectChanged`. As with the simulation state, the session publishes it when the value differs from the last one published.

`modified` compares the circuit and the positions with those last saved. A counter would be wrong after undoing to the saved state or merging settings.

### D5. A loaded circuit is replayed
`schematic` rebuilds a saved circuit in an empty `Schematic` with the operations that already exist: place, add, change the text, label and configure. Every rule applies without a second validator. The result has to be equal to the saved one, except for the parameters that the saved one does not have, which take their default value. This also detects a component whose pins changed in the library.

The session checks the settings of the instruments with the functions of `configure_oscilloscope` and `configure_multimeter`, on the rebuilt circuit. Only when everything passes does it replace its own content. `new_project` uses the same replacement with an empty circuit and no lock.

```mermaid
flowchart TD
    A[open_project] --> B{Simulation active?}
    B -- yes --> R[Rejected: nothing changes]
    B -- no --> C{Lock obtained?}
    C -- no --> R
    C -- yes --> D{Files read and valid?}
    D -- no --> R
    D -- yes --> E{Circuit rebuilt equal?}
    E -- no --> R
    E -- yes --> F{Settings and positions valid?}
    F -- no --> R
    F -- yes --> G[Replace content, folder and lock]
    G --> H[Clear history and overloads]
    H --> I[Publish both events]
```

### D6. Two files, one new format
`schematic.json` is the existing `Circuit`. `project.json` is a new schema with `format_version`, `closed_switches` and `wiper_positions`. The positions stay out of the circuit format because they are not part of the drawing, and the compiler and the canvas would have to ignore them.

The printer of `contracts` writes indented text. Its keys are already sorted, and lists keep the order of creation.

A push button is left out of `closed_switches`: it is only closed while it is held.

### D7. Storage behind a port
`contracts` gets `IProjectStore`, which `docs/Proposal.md` already names, with four operations: create and lock the folder of a new project, lock an existing one, read a project and write a project. Creating is rejected when the folder has other content. `session` has the implementation with files, without Qt, and receives it in its constructor as it receives the simulator.

Each file is written to a temporary one in the same folder, flushed to the disk and renamed over the old one. `schematic.json` goes first. A crash between both leaves complete files, at worst with positions of components that are not there, which are ignored when opening.

### D8. The lock belongs to the operating system
The store opens `.lock` in the folder, takes `flock` on it without waiting and writes the PID, which the error shows. The session keeps the lock as a handle. The kernel releases it when the process dies, so there are no stale locks. The file is opened with `O_CLOEXEC`, so that the simulation worker does not inherit it, and stays in the folder after closing.

Opening the project that the session already has open reuses its handle.

*Alternative:* only the PID in the file. Rejected: a PID can be reused, and checking and writing it is not atomic.

### D9. Changes outside are found by content
Reading and writing a project return the exact text of both files, and the session keeps it. Before it saves to its own folder, the store reads the files again and compares. A different text rejects the save with `project_changed_outside`; a missing file has nothing to lose and is written again. The optional field `replace_outside_changes` of `save_project` skips the comparison. It does not allow saving over another project, which stays rejected with `project_exists`.

Opening the folder of the own project again is how the files are loaded: it already discards the content of the session.

```mermaid
flowchart TD
    A[save_project in its own folder] --> B{Same text as last read or written?}
    B -- yes --> C[Write both files and keep their text]
    B -- no --> D{replace_outside_changes?}
    D -- yes --> C
    D -- no --> E[Rejected: project_changed_outside]
    E --> F{Question in the window}
    F -- Load --> G[open_project in the same folder]
    F -- Replace --> H[save_project with replace_outside_changes]
    F -- Cancel --> I[Nothing changes]
```

*Alternatives:*
* The date of the files. Rejected: `git` and copies change it without changing the content, and two changes can have the same one.
* Watching the folder while the project is open. Rejected for now: it needs a service for each platform and still needs this check when saving.

### D10. Recent projects belong to the window
The list is a preference of the user, not part of a project, so it is stored with `QSettings`, like the layout of the window, and the tests can redirect it. The session does not know it. The window updates the stored list on each opening or saving, not when it closes, so that a crash does not lose it.

### D11. Startup circuit
`Session`, not `ISession`, gets an operation that takes the current state as the initial one. `apps/zener` calls it after executing the commands of `--circuit`. Without it, the user could undo the sample piece by piece and would be asked to save it on closing.

## Risks / Trade-offs

* **The files change outside Zener while the project is open** -> detected when saving (D9). The user learns it only then, and has to choose one version or save in another folder. A change in the instant between the comparison and the writing is not detected.
* **The folder is deleted or moved while the project is open** -> saving is rejected with `project_unwritable`, and *Save as* keeps the work.
* **A project in a folder without write permission cannot be opened**, because the lock needs a file -> the error says it. The user can copy the folder.
* **`flock` can fail or be local on some network file systems** -> a failure rejects the opening. On those where it is local, two computers can open the same project.
* **A component of the library that changes its pins makes older projects unreadable** (point 5 of the proposal) -> loud and without data loss. The copy of the components in the project solves it when it exists.
* **`.lock` appears in the `git` of the user** -> it can be ignored there.
* **A command of an agent could start or open a project over unsaved changes**, because the question is in the window -> no agent can send commands yet. The change that adds the MCP server has to decide it.
* **The lock only exists on Linux and macOS** -> Windows belongs to Phase 4, behind the same port.
