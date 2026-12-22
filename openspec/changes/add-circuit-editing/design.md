# Design

## Context

The canvas of `TASK-021` keeps a selection and emits commands. `schematic` validates each command and owns the circuit. Nets are computed from coordinates, so moving a pin without its wires breaks the connection.

## Goals / Non-Goals

**Goals:** correct a drawing without starting again, keep the connections when a component moves, and simulate components that are not ideal.

**Non-Goals:** history, automatic routing around other elements, and new component types.

## Decisions

**D1. One command for each user action.** `move_elements` has the UUIDs and an offset, `delete_elements` has the UUIDs, and `set_parameters` has one UUID and the values that change. A list is applied whole or not at all, so a selection needs no transaction.
* The offset is relative, so all the selected elements keep their arrangement.

**D2. `schematic` decides how wires follow.** The canvas only sends what moves and how far. The same command gives the same circuit from the interface, an agent or a test.
* A selected wire moves whole.
* The end of any other wire moves when it lay on a pin of a moved component or on a moved wire.
* When the segment of that end stops being horizontal or vertical, the wire gets one corner. The corner keeps the line of the old segment, so other wires that end on that line are more likely to stay connected.
* When the next point is a corner of the same wire and no other element touches the two segments that it joins, that corner slides instead. Without this, each movement would add another corner.
* A point in the middle of a straight stretch next to the moved end is removed when no other element touches that stretch. Without this, moving both ends would add two corners.
* Repeated points are removed. A wire left with a single point is deleted.

**D3. Limits of moving.** These connections are not kept, and the colors of the nets show it:
* A pin that lay in the middle of a wire that is not selected.
* Two pins that touched without a wire, when only one component moves.
* An end of a selected wire that lay on an element that does not move.

A moved element or a new corner can also touch something else, and then they are connected, as when drawing.
* Alternative rejected: refusing those movements. The user could not cross a wire while arranging the circuit.

**D4. Parameters.** `set_parameters` changes only the values that it names.

| Component | Parameter | Default | Unit |
| :--- | :--- | :--- | :--- |
| `dc_source` | `voltage` | 5 | V |
| `dc_source` | `internal_resistance` | 0.1 | ohm |
| `resistor` | `resistance` | 1000 | ohm |
| `switch` | `closed_resistance` | 1 | ohm |
| `led` | `saturation_current` | 1e-20 | A |
| `led` | `emission_coefficient` | 2 | none |
| `led` | `series_resistance` | 2 | ohm |
| `led` | `nominal_current` | 0.02 | A |

* The defaults of the switch and the LED are the constants that their descriptors have today. The source goes from ideal to 0.1 ohm, which changes the LED current of the sample circuit by less than 0.1 %.
* The internal resistance also makes a shorted source simulate, instead of failing in ngspice.
* The open switch keeps its 1e9 ohm.

**D5. Positive values.** A descriptor can list in `positive` the parameters that must be above zero. All of the table are in it except `voltage`. `schematic` checks it when a component is placed and when its parameters change.
* The field is optional, so existing descriptors and tests stay valid.
* A resistor of 0 ohm is rejected: a wire does that.

**D6. Nominal current.** `light.nominal_current` stays in the descriptor. When the component has a parameter with that name, its value is used instead. The brightness function of `library` does not change; `session` passes it the right value.

**D7. Gestures.** A drag that starts on the body of a selected component moves the selection; on another component, it selects it and moves it.
* The preview shows the moved elements at the grid position under the mouse. The wires that follow are drawn when the new circuit arrives, because the canvas does not know D2.
* `Escape` cancels a drag. A drag that ends where it began emits nothing.
* A double click on a body emits `editRequested` with the UUID. During a wire, it still finishes the wire.

**D8. Dialog.** `ParameterDialog`, in `modules/ui`, receives a `contracts::Component` and gives a `set_parameters` command with the values that changed.
* It shows a name and a unit for each parameter of D4, from a table in `ui`, as the symbols are. A parameter without an entry shows its identifier.
* It accepts numbers such as `4700` and `1e-20`. A text that is not a finite number cannot be accepted. The rest is checked by `schematic`, and the window shows its error.

## Traceability

| Capability | Test suites |
| :--- | :--- |
| `contracts` | `ContractsConformanceTests`, `ContractsJsonTests`, new cases |
| `library` | `ComponentLibraryTests`, `ShippedComponentLibraryTests`, new cases |
| `schematic` | `CircuitEditingTests`, new |
| `library` with `schematic` | `RealComponentTests` (label `ngspice`, real worker), new |
| `session` | `SessionTests`, in `TASK-020` |
| `ui` | `WiringCanvasEditingTests` and `ParameterDialogTests`, new, only `debug` and `release` |

## Risks / Trade-offs

* [An accidental `Delete` loses work] → Accepted by `@developer` until there is a history.
* [Moving creates a connection that the user did not want] → The net colors and the junction dots show it at once.
* [A diode curve far from the usual makes ngspice fail] → D5 stops the values that are never valid. The rest ends in the failed state with its error.
