# session/project-files Specification

## Purpose

Keeps a project in a folder of readable files, and protects its content when it is opened, saved or used by two instances at once.

## Requirements

### Requirement: Saved project
The command `save_project` SHALL write the circuit and the positions of its switches and wipers to the folder of the project, or to the folder in the command, which becomes the one of the project. It SHALL be accepted in any simulation state and SHALL NOT change the history.

#### Scenario: Save and open
- **WHEN** a project with a closed switch and a wiper at 0.25 is saved, and another session opens it
- **THEN** the circuit and both positions are equal

#### Scenario: Save again
- **WHEN** a project is saved without a path after it was saved in a folder or opened from it
- **THEN** that folder has the current circuit

#### Scenario: Project without a folder
- **WHEN** a project that never had a folder is saved without a path
- **THEN** it is rejected with the code `no_project_path`

### Requirement: Other content is never overwritten
Saving to a folder that is not the one of the project SHALL be rejected with the code `project_exists` when that folder exists and is not empty. Saving SHALL NOT touch files that do not belong to the format.

#### Scenario: Folder of another project
- **WHEN** a project is saved to the folder of another one
- **THEN** it is rejected and the files of the other one do not change

#### Scenario: File of the user
- **WHEN** the folder of the project has a file `notes.txt` and the project is saved
- **THEN** the file is still there without changes

### Requirement: Files changed outside
Saving to the folder of the project SHALL be rejected with the code `project_changed_outside` when the content of one of its files is not the one that the session last read or wrote, unless the command orders to replace it. The session SHALL keep its changes as unsaved.

#### Scenario: Changed file
- **WHEN** another program changes `schematic.json` of the open project and the project is saved
- **THEN** the command is rejected and the file keeps the content of the other program

#### Scenario: Replaced on purpose
- **WHEN** the project is saved again with the order to replace the changes made outside
- **THEN** the files have the circuit of the session, and the next save is accepted without that order

#### Scenario: Loaded again
- **WHEN** the session opens again the folder of its own project after another program changed it
- **THEN** it has the circuit of the files, and the next save is accepted

#### Scenario: Same content
- **WHEN** another program writes the files again with the same content
- **THEN** saving is accepted

#### Scenario: Deleted file
- **WHEN** another program deletes `schematic.json` and the project is saved
- **THEN** saving is accepted and the file is back

### Requirement: Failed save
When a project cannot be written, the session SHALL reject the command with the code `project_unwritable`, keep its changes as unsaved, and leave each file of the folder either as it was or complete.

#### Scenario: Folder without permission
- **WHEN** the folder of an opened project loses its write permission and the project is saved
- **THEN** the command is rejected, the saved files do not change and the project still has unsaved changes

### Requirement: New project
The command `new_project` SHALL leave the session with an empty circuit, no folder, no unsaved changes and an empty history. It SHALL NOT change any file, and SHALL be rejected with the code `simulation_active` while the simulation is running or paused.

#### Scenario: New after a saved project
- **WHEN** a session with a saved project executes `new_project`
- **THEN** the circuit is empty, the project has no folder, there is nothing to undo and the saved files do not change

#### Scenario: During a run
- **WHEN** `new_project` is executed while the simulation is running
- **THEN** it is rejected and nothing changes

### Requirement: Opened project
The command `open_project` SHALL replace the circuit, the positions and the folder of the session with those of the project, with an empty history. It SHALL be rejected with the code `simulation_active` while the simulation is running or paused.

#### Scenario: Previous circuit
- **WHEN** a session with a circuit, a history and the overloads of a stopped run opens a project
- **THEN** it only has the circuit of the project, nothing to undo or redo, and no overloads

### Requirement: Project that cannot be opened
A folder that cannot be read SHALL be rejected with the code `project_unreadable`, and invalid content with the code `invalid_project`. The session SHALL keep its circuit, its history and its folder.

#### Scenario: Missing file
- **WHEN** the folder has no `schematic.json`
- **THEN** the command is rejected with the code `project_unreadable` and nothing changes

#### Scenario: Invalid content
- **WHEN** the circuit has a component that the library does not have, an oscilloscope with a setting out of range, or a wiper at 1.5
- **THEN** the command is rejected with the code `invalid_project`, the message names the cause and nothing changes

#### Scenario: Position of a missing component
- **WHEN** the settings have the position of a switch that the circuit does not have
- **THEN** the project is opened without that position

### Requirement: Project lock
A project that a session has open SHALL be rejected with the code `project_locked` in any other session, in the same process or in another one. The lock SHALL end when the session starts a new project, opens or saves another folder, when it is destroyed and when its process dies.

#### Scenario: Two sessions
- **WHEN** a session opens a project that another session has open
- **THEN** it is rejected, and it is accepted after the other session is destroyed

#### Scenario: Process killed
- **WHEN** the process that has a project open is killed
- **THEN** another session can open the project

#### Scenario: Rejected opening
- **WHEN** a session with a project open fails to open another one
- **THEN** its own project is still locked and the other one is not

### Requirement: Project query
The session SHALL return the folder of the project, whether it has unsaved changes, and whether there is something to undo and to redo. An event SHALL report when any of them changes.

#### Scenario: Change and save
- **WHEN** a component is moved in a saved project and the project is saved again
- **THEN** the project has unsaved changes after the movement and none after saving, and one event is published each time

#### Scenario: Undo to the saved state
- **WHEN** a component is moved in a saved project and the movement is undone
- **THEN** the project has no unsaved changes

#### Scenario: Moved wiper
- **WHEN** a wiper moves in a saved project
- **THEN** the project has unsaved changes

### Requirement: Circuit at startup
A session SHALL be able to take its circuit at startup as the initial state of a project without a folder, with no unsaved changes and nothing to undo.

#### Scenario: Sample circuit
- **WHEN** the commands of the sample circuit are executed and the session takes the result as its initial state
- **THEN** there is nothing to undo and there are no unsaved changes
