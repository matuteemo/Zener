# Design

## Context

See `proposal.md` for the motivation. The current state that shapes the approach:

* A component is a descriptor in `assets/library/`: pins, parameters and lines of a SPICE model. The compiler replaces `{pin.x}` with the node of each pin, and a model can also name the node `0`, as `op_amp.json` does.
* The compiler rejects a circuit in which no component has the identifier `ground`.
* `ParameterDialog` builds one field for each parameter. It already names `voltage`, `amplitude`, `frequency`, `offset` and `internal_resistance`, and accepts negative numbers in the ones that the descriptor does not list as positive.
* The canvas draws the reference of a component and none of its values.

## Goals / Non-Goals

**Goals:**

* Reuse the models, the parameters and the dialog of the existing sources.
* Keep the knowledge about each component in its descriptor.

**Non-Goals:**

* A general system of texts for the values of all the components.

## Decisions

### D1. Two new descriptors with one pin
`dc_supply` and `ac_supply` copy the model, the parameters and the positive parameters of `dc_source` and `ac_source`, and write `0` where those have `{pin.negative}`. Their pin is `output`, at the end of the lead.

*Alternative:* a visual variant of the existing sources that hides one pin. Rejected: the number of pins is part of the descriptor, and the canvas, the connectivity and the compiler would need a special case each.

### D2. The descriptor declares that it provides the ground
`component.json` gets the optional field `provides_ground`. The two supplies set it to `true`. The compiler accepts a circuit that has a ground component or a component that declares the field.

*Alternatives:*
* Look for the node `0` in the model. Rejected: the amplifier uses it for its internal nodes, and an amplifier without any ground has no reference for its pins.
* A list of identifiers in the compiler, next to `ground`. Rejected: the next component of this kind would need a change in the code.

### D3. The rest of the ground rules stay
The net of a ground component is still the only one that gets the name `0`. A circuit with supplies and no ground component has no net with that name, and its models use the node `0` directly. A supply whose pin is connected to nothing is still an unconnected pin, and a circuit with only ground components still has nothing to simulate.

```mermaid
flowchart TD
    A[Compile the circuit] --> B{Ground component or<br/>provides_ground?}
    B -- no --> C[Error: no ground]
    B -- yes --> D{Only ground components?}
    D -- yes --> E[Error: nothing to simulate]
    D -- no --> F{Unconnected pin?}
    F -- yes --> G[Error: names the pin]
    F -- no --> H[Netlist]
```

### D4. No measured current
The supplies do not declare `current`, because the library reserves it for components with two pins. That leaves them out of the current probes without any change.

### D5. The value text belongs to the interface
The text is made from the parameters of the component with the existing `engineeringText`, which rounds to four digits. A positive DC voltage gets a `+`. The text stays outside the symbol, on the side without the lead, and is upright in every rotation. It is not an element of the circuit: it is not selected or moved on its own, and nothing is saved.

*Alternative:* put the value in the reference. Rejected: a reference only has letters and digits, and it would not follow the voltage.

## Risks / Trade-offs

* **Two supplies with different voltages on the same net** -> a large current through their internal resistances, as with two sources today. No new warning.
* **A supply looks like a source with two pins in the lists and the errors**, because both are named `V1` -> the symbol and the value tell them apart on the schematic.
* **The text can lie over a nearby wire** -> the user moves the supply or adds a wire. The reference text has the same limit until it is dragged.
* **Four digits hide a small difference**, such as 12.0001 V -> the dialog shows the exact value.
