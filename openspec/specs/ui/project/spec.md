# ui/project Specification

## Purpose

Lets the user undo and redo changes, start, open and save projects, and know when there is unsaved work, from the main window.

## Requirements

### Requirement: History controls
The window SHALL offer *Undo* and *Redo* in the header and with the standard shortcuts of the platform. Each one SHALL execute its command, and be enabled only when there is something to undo or to redo and the simulation is neither running nor paused.

#### Scenario: Available after a change
- **WHEN** the session reports that there is something to undo and nothing to redo, while stopped
- **THEN** *Undo* is enabled and *Redo* is not

#### Scenario: During a run
- **WHEN** the simulation is running and there is something to undo
- **THEN** *Undo* is disabled

### Requirement: Project controls
The window SHALL offer *New*, *Open*, *Save* and *Save as* in the header and with the standard shortcuts of the platform. All of them SHALL be disabled while the simulation is running or paused.

#### Scenario: Save with a folder
- **WHEN** the project has a folder and the user triggers *Save*
- **THEN** the window executes `save_project` without a path and shows no dialog

#### Scenario: Save without a folder
- **WHEN** the project has no folder and the user triggers *Save*
- **THEN** the window asks for a name, as *Save as* does

#### Scenario: Name without the extension
- **WHEN** the user chooses the name `filter` in *Save as*
- **THEN** the window executes `save_project` with a path that ends in `filter.zener`

#### Scenario: Rejected command
- **WHEN** the session rejects the opening or the saving of a project
- **THEN** the window shows the message of the session

### Requirement: Recent projects
The window SHALL list the last 10 projects opened or saved, the latest first and without repetitions, and keep the list between runs of the application. Choosing one SHALL open it as *Open* does. The list SHALL be disabled while the simulation is running or paused.

#### Scenario: Order
- **WHEN** the projects `a`, `b` and `a` are opened in that order
- **THEN** the list has `a` and `b`, in that order

#### Scenario: Next run
- **WHEN** a project is opened and the application starts again
- **THEN** the project is in the list

#### Scenario: Rejected opening
- **WHEN** the session rejects the opening of a project that is not in the list
- **THEN** the project is not added

#### Scenario: Deleted folder
- **WHEN** the user chooses a project whose folder no longer exists
- **THEN** the window shows the error and removes the project from the list

### Requirement: Question about changes made outside
When the session rejects a save because the files changed outside, the window SHALL ask whether to load them, replace them or cancel, and say that loading discards the unsaved changes. Loading SHALL be disabled while the simulation is running or paused.

#### Scenario: Replace
- **WHEN** the user chooses to replace them
- **THEN** the window executes `save_project` with the order to replace the changes made outside

#### Scenario: Load
- **WHEN** the user chooses to load them
- **THEN** the window executes `open_project` with the folder of the project, without another question

#### Scenario: Question during a run
- **WHEN** the user closes the window during a run, chooses to save and the files changed outside
- **THEN** the question offers replacing and cancelling, and loading is disabled

#### Scenario: Cancel while closing
- **WHEN** the question appears because the user chose to save while closing the window, and the user cancels
- **THEN** the window stays open and the files do not change

### Requirement: Project in the title
The title of the window SHALL show the name of the project, or that it has none, and a mark while it has unsaved changes.

#### Scenario: Unsaved change
- **WHEN** the project `filter.zener` gets a change and is then saved
- **THEN** the title has `filter`, with the mark after the change and without it after saving

### Requirement: Question about unsaved changes
Before it closes, starts a new project or opens another one, the window SHALL ask whether to save, discard or cancel when there are unsaved changes. It SHALL continue only when the changes were saved or discarded.

#### Scenario: Cancel
- **WHEN** the user closes the window with unsaved changes and cancels
- **THEN** the window stays open and no command is executed

#### Scenario: Discard
- **WHEN** the user closes the window with unsaved changes and discards them
- **THEN** the window closes and no command is executed

#### Scenario: Save that fails
- **WHEN** the user closes the window with unsaved changes, chooses to save and the session rejects it
- **THEN** the window stays open and shows the message

#### Scenario: Without changes
- **WHEN** the user closes the window without unsaved changes
- **THEN** it closes without a question
