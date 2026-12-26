# Design

## Context

See `proposal.md` for the motivation. The session already measures the net of any pin and the current of any component with two pins without loading the circuit, and already changes the signals that the worker streams during a run. What is missing is an element that names a point, and a shorter list.

Three facts of the code shape the approach:

* The compiler numbers the nodes by going through the pins of every component in reference order, and calls a pin unconnected when its net has no other pin.
* The session refers to nets by an index that is only valid for one version of the circuit.
* A channel without a signal is read as 0 V, because that is what a grounded net gives.

## Goals / Non-Goals

**Goals:**

* A probe can never change the netlist, not even the name of a node.
* A probe moved during a run never mixes two signals in one trace.

**Non-Goals:**

* A general way to edit the circuit during a run.
* Undo of probe commands, which comes with the shared undo stack.

## Decisions

### D1. A probe is an element of its own, not a component

The circuit gets an optional list `probes`, beside `components` and `wires`.

* *A library component with one pin and an empty model:* rejected. Its pin would count as a connection and hide an unconnected pin, and it would take part in the numbering of the nodes, so moving it during a run would make the other channels read another node. Each of those places would need an exception.

The commands and queries of components stay as they are. `library` does not change.

### D2. Format

`Probe` has `id`, `reference`, an optional `label`, and exactly one of:

* `position`, a point: voltage probe.
* `target`, `{component_id, pin}`: current probe. Its place is the one of the pin, so it is not stored and cannot disagree with it.

The kind is not a field, because it would repeat what the other two say. The generator does not support alternatives inside an object, so `schematic` checks that there is exactly one, as it already checks other rules between fields.

### D3. Commands

| Command | Fields | Use |
| :--- | :--- | :--- |
| `place_probe` | `id`, `reference`, `position` or `target` | New probe |
| `move_probe` | `probe_id`, `position` or `target` | One probe to another place. It cannot change its kind |
| `set_probe_label` | `probe_id`, `label` | An empty label brings the reference back |

`delete_elements` and `move_elements` also accept probes, so a selection of components, wires and probes is one command.

### D4. Probe of a channel

`OscilloscopeChannel` and `MultimeterSettings` get an optional `probe_id` beside `source`. Both at once are rejected.

* *A field inside `ChannelSource`:* rejected. `component_id` would have to become optional, which changes an approved format and every reader of it.

### D5. Net of a voltage probe

`CircuitNets` gets one optional net for each probe. The place is searched in this order: the net of a pin at that point, and then the net of the first wire of the circuit that passes through it. Nothing at that point gives no net.

Where two wires cross without a connection, the probe reads the first one. The canvas draws the probe in the color of its net, so the user sees which one it is.

### D6. Probes that follow

```mermaid
flowchart TD
    A["Elements moved"] --> B{"Is the probe named<br/>in the command?"}
    B -- yes --> M["Same offset"]
    B -- no --> C{"On a pin of a<br/>moved component?"}
    C -- yes --> M
    C -- no --> D{"On any other pin?"}
    D -- yes --> S["Stays"]
    D -- no --> E{"On a wire?"}
    E -- no --> S
    E -- yes --> F{"Did the whole<br/>wire move?"}
    F -- yes --> M
    F -- no --> G["Closest point of<br/>the new route"]
```

The closest point of a route with horizontal and vertical segments whose corners are on the grid is also on the grid. If the wire disappears because it has no length left, the probe goes to the place where its two ends met. The same rule applies to `move_wire_end`.

### D7. Three results of a source, not two

What a channel observes becomes one of three: a signal, with its sign; a grounded net, which is 0 V; or nothing, for a probe on no net or on a net without a name. The third one gives no samples. Without it, a loose probe would show 0 V, which looks like a measurement.

A current probe on the second pin gives the measured current with the opposite sign. The change of sign is made in `session` when it distributes the samples, so the protocol of the worker does not change.

### D8. Probes during a run

The session accepts `place_probe`, `move_probe` and `set_probe_label` in any state, and `delete_elements` and `move_elements` when every element that they name is a probe. After each one it finds again what each channel observes:

```mermaid
flowchart TD
    A["Probe command accepted"] --> B["Find the signal and sign<br/>of each channel"]
    B --> C{"Same as before?"}
    C -- yes --> D["Keep the capture"]
    C -- no --> E["Empty the capture<br/>and spectrum of that channel"]
    E --> F["Ask the worker for<br/>the new signals"]
```

Because the comparison uses the signal, a probe that moves along the same net keeps its trace. `instruments` needs a way to empty one channel, since today only a change of settings does it.

The spectra computed from the previous signal are discarded with the revision number that already exists.

### D9. Names

References of probes are unique among probes. They do not reach the netlist, so they may repeat the reference of a component. The name shown is the label or, without one, the reference, and no two probes may show the same name. Letter case does not count.

## Risks / Trade-offs

* **`CircuitChanged` is now published during a run** → The window rebuilds its lists and drawings with that event, and it assumed a stopped simulation. The tests of the window must place and move a probe during a run and check that the main graph and the panels keep their choices.
* **A new trace after each move** → With a slow time base the screen fills slowly. It is the honest result, because the earlier samples belong to another point.
* **Fewer signals within reach** → A user without probes finds the list almost empty. The entry `Not connected` and the help text name the probes.
* **Two pins at the same place** → The canvas chooses the component whose body is closer to the mouse, and the arrow of the current probe shows which one it is.
