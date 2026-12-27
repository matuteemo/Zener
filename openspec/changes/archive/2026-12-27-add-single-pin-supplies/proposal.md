# Proposal

## Why

A DC or AC source has two pins, so every supply of a circuit needs a wire to the circuit, another one to the ground and the right orientation. An amplifier with two supplies takes two sources, four wires and a ground before anything can be measured. A source with a single pin, placed on the exact point that it feeds, removes those wires and the doubt about the polarity.

## What Changes

* **DC supply** (`dc_supply`) and **AC supply** (`ac_supply`): two new components with one pin. Their other end is always the ground, inside the component.
* **Polarity as a value.** The DC supply has the parameters of the DC source: `Voltage (V)` accepts `5`, `-5` or any other number, and the pin gets that voltage against the ground. The AC supply has the parameters of the AC source, and a negative amplitude inverts the wave.
* **Same edition.** A double click opens the dialog that the sources already have.
* **Own symbols.** A circle with one lead. Inside, a line over three dots for DC and a sine wave for AC.
* **Value on the schematic.** The value is drawn next to the symbol, with its sign for DC: `+12 V`, `-12 V`, `1 V 100 Hz`. Without the `+` and `-` of the two-pin sources, it is the only way to see the polarity.
* **The internal ground counts.** A circuit with one of these supplies can be simulated without a ground component. Today the compiler rejects every circuit without one.

The sources with two pins do not change, and neither does any existing circuit.

**Out of scope:**

* A supply with one pin for pulses.
* The value of the other components on the schematic.
* A current probe on these supplies. Only components with two pins accept one.
* Supplies that follow a component placed directly on their pin. They behave like any other component: a wire between both keeps them joined.

**Points for `@developer` to approve:**

1. **Names.** `dc_supply` and `ac_supply` in the library, `DC supply` and `AC supply` in the *Sources* category. Their references start with `V`, like those of the other sources.
2. **Text of the AC supply.** It gives the amplitude and the frequency. The offset is only in the dialog.
3. **Approved tests that change**, because the library has two more components:

   | Test | Today | After |
   | :--- | :--- | :--- |
   | Number of entries in `ComponentMenuTests.cpp` (lines 162, 243 and 255) | 25 | 27 |
   | *Sources* category in `ComponentMenuTests.cpp` (line 151) | four components | the same four, `dc_supply` and `ac_supply` |

   Any other test that turns out to list every component is changed in the same way and shown before the code is written.
4. **Ownership (`AGENTS.md` section 1).** `@claude` does the format, `library` and `schematic`. `@antigravity` does the symbols, the text and the panel, requested through `docs/sync/`.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `contracts`: a component descriptor can declare that it provides the ground.
- `library`: the two supplies.
- `schematic`: circuits that can be simulated without a ground component.
- `ui`: the two supplies in the component library panel.
- `ui/components-and-editing`: symbols and value text of the supplies.

## Impact

* **Code:** `specs/schemas/component.json`, `assets/library/`, `modules/{schematic,ui}` and the tests of `contracts` and `library`. `session`, `sim` and `instruments` do not change.
* **Formats:** one optional field in the component descriptor. The project format and the commands do not change.
* **Dependencies:** none.
