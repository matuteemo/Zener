# Design

## Context

See `proposal.md` for the motivation. The canvas already draws selected wires, deletes them and sends them in `move_elements`, and the circuit already moves a wire that a command names. Two parts are missing: gestures that reach a wire without `Ctrl`, and a way to move one end alone.

## Goals / Non-Goals

**Goals:**

* One gesture gives one command, so a rejected command never leaves half a change.
* Leaving a pin really disconnects the wire from it.

**Non-Goals:**

* Changing how wires follow a component that moves.
* Avoiding other elements when the new route is chosen.

## Decisions

### D1. A command of its own

`move_wire_end` has `wire_id`, `end` (`first` or `last`, the points of the wire in their order) and `position`.

* *Delete and add again:* rejected. They are two commands, and if the second fails the wire is lost. There is no undo.
* *A command with every point of the wire:* rejected. The canvas would have to calculate the route, which belongs to `schematic`.

### D2. Route of the moved end

The route used when a component moves cannot be reused as it is. It may add a corner at the old position of the end, which is correct when the pin moves too. Here the pin stays, and a corner on it would keep the connection.

`old` is the position that the end leaves, `next` the point beside it and `target` the new position. If `target` is in line with the segment, the end moves to it directly. Otherwise the circuit takes the first of these routes that does not touch `old`:

1. If the wire has a corner at `next`, slide that corner. Valid only if no other element touches the two segments beside it, without counting what is at `old`.
2. Keep the line of the segment and add a corner on it, level with `target`.
3. Add the corner level with `next`, on the line of `target`.

```mermaid
flowchart TD
    A["target, old, next"] --> B{"In line with<br/>the segment?"}
    B -- yes --> C["Move the end directly"]
    B -- no --> D{"Can the corner<br/>at next slide?"}
    D -- yes --> E["Slide the corner"]
    D -- no --> F{"Does the corner on the<br/>old line avoid old?"}
    F -- yes --> G["Add that corner"]
    F -- no --> H["Add the corner<br/>level with next"]
```

Repeated points are removed at the end. The code goes in its own file of `modules/schematic/src`, and shares with `Movement.cpp` only what both need.

### D3. What a gesture reaches

Order at the place where the button is pressed, with no placement or wire in progress and the simulation stopped:

```mermaid
flowchart TD
    A["Button pressed"] --> B{"Drag from an end of the<br/>only selected element?"}
    B -- yes --> C["Move that end"]
    B -- no --> D{"Text or body<br/>of a component?"}
    D -- yes --> E["As today"]
    D -- no --> F{"Pin?"}
    F -- yes --> G["Click: start a wire<br/>Drag: box"]
    F -- no --> H{"Wire?"}
    H -- yes --> I["Click: select it<br/>Drag: move the selection"]
    H -- no --> J["Click: start a wire<br/>Drag: box"]
```

A wire is reached through the closest grid point, with `wireAt`, as `Ctrl` + click does today. The end must belong to the only selected element because several wires may end on the same pin.

`SchematicCanvas.cpp` has 489 lines, so the new gestures go in their own file, as `CanvasOperation.cpp` does.

### D4. Preview

`ui` does not calculate the route of D2. While dragging, it draws the wire from its fixed end to `next` and from there to the mouse with a right angle. The final route may have its corner in another place.

### D5. Mark of a connected terminal

A pin that lies on a wire gets the dot of a junction, filled and in the color of the net. `@developer` rejected a hollow circle in the color of the symbols after seeing it. The rule that chooses the dots changes, and the drawing does not.

## Risks / Trade-offs

* [Branches can no longer start on a wire with a click] → They are drawn from the other end and finished on the wire. The help text of the window says so.
* [A wire that gets shorter or slides leaves loose a branch that ended on it] → Accepted: D2 slides only when nothing touches the wire, and the branch keeps its position and is visible as loose.
* [The new route may cross a pin or a wire and connect to it] → Accepted: the same happens today when a component moves. The net colors show it.
* [Without new tests, a regression in D2 or D3 would go unnoticed] → The scenarios are checked by hand (`tasks.md`, group 4). `@developer` accepted this when waiving the tests.
* [A dot on a pin no longer tells whether one or several wires meet there] → Accepted: the wires themselves show it.
