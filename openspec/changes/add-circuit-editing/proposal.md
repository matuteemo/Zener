# Proposal

## Why

`@developer` tried the wiring window of `TASK-021` and needs to correct a drawing without starting again, and to use components that are not ideal. Today an element cannot be moved or deleted, and its values are fixed when it is placed.

## What Changes

* **Move:** dragging a component moves the whole selection. The wires that end on it follow, with corners when they are needed.
* **Delete:** the `Delete` key removes the selection.
* **Edit parameters:** a double click on a component opens a dialog with its values.
* **Real components:** the source gets an internal resistance, the switch a resistance when closed, and the LED its diode curve and its nominal current, all editable.
* **Three new commands:** `move_elements`, `delete_elements` and `set_parameters`, defined in `specs/schemas/commands.json`.

**Out of scope:**

* *Undo/Redo*. **A deleted element cannot be recovered.** `@developer` accepted it on 2026-12-22: the history belongs to `session`, which does not exist yet.
* Rotating a placed component, changing its reference, copy and paste, and editing the points of a wire.
* Prefixes such as `4.7k` in the dialog, and showing values on the canvas.
* Tolerances, temperature and noise. "Real" means here the resistances and the diode curve listed above.
* Editing during a simulation, which the `session` spec already rejects.

**Deviation that this proposal asks to approve.** `AGENTS.md` §3.2 puts commands on the `UndoStack`. These three edit the circuit without history, as those of `add-session-core` do. The sprint that adds the history must include them.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

They are still in `add-session-core`, so the deltas of this change only add requirements.

- `contracts`: three commands, and the parameters that must be positive.
- `library`: parameters of real components.
- `schematic`: moving, deleting and changing parameters.
- `session`: accepts the three commands.
- `ui`: gestures and the parameters dialog.

## Impact

* **Code:** `specs/schemas/`, `tools/` if the generator does not support a list of UUIDs, `assets/library/`, `modules/contracts`, `modules/library`, `modules/schematic`, `modules/ui` and `tests/manual/wiring_window`.
* **Dependencies:** none.
* **Approved tests:** none has to change. The shipped values keep the LED current of the sample circuit within its 1 % limit.
* **Order:** `TASK-022` goes after `TASK-021`. `TASK-020` implements the `session` part, because `session` does not exist yet.
