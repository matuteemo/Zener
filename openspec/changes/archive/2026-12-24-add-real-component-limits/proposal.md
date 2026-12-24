# Proposal

## Why

The circuits simulated here will be built on real boards, and today a circuit can destroy its parts without any notice: no component has a limit, no transistor breaks down, and the operational amplifier behaves like no part that can be bought. The component format also has no place for part numbers, ratings or pads, and adding one costs a migration once projects can be saved.

The evidence is in the draft report `docs/arch/2026-12-24_arch_component-model-accuracy.md`.

## What Changes

* **Component format.** Optional fields for the real part, its limits, the tolerance of its parameters, its pads and the origin of its values. Every current descriptor stays valid.
* **Operational amplifier as an LM358.** Its output no longer reaches the supplies, its current is limited, and it consumes current at rest. **BREAKING** for the default behavior of `op_amp`: with supplies of 9 V and -9 V and the 10 kOhm feedback of the test, its output ends at about 7.7 V and -8.3 V instead of 9 V and -9 V.
* **New `instrumentation_amplifier`, an AD620.** One external resistor sets its gain. It is not an operational amplifier, so it has its own component, pins and symbol.
* **Five new LEDs** by color: red, yellow, green, blue and white. The current `led` stays as a generic one, without limits, so that existing circuits keep their values.
* **Breakdown** between drain and source in both MOSFETs, and between emitter and base in both bipolar transistors. Their other DC behavior stays the same.
* **Overload warnings.** During a run, the simulator compares voltage, current and power with the absolute maximum of each part. The session reports each overload with its component, value and limit. The run continues.
* **Two new parameters:** power rating of the resistor (0.25 W) and voltage rating of the capacitor (25 V).

**Out of scope:**

* Tolerances of the solver. They are a separate fix that goes first.
* Tolerance analysis, derating, temperature and junction temperature (Phase 2). The tolerance is only stored.
* Footprints, project files and a library version, which belong with project saving.
* A selector of part numbers, vendor models, and the other corrections of the report: transistor gain at low current, electrolytic capacitor, battery presets, and defaults of switches, coils and generators.
* Limits of the generic `led`, inductor, potentiometer, switches, sources and instruments. They have no part or rating yet.

**Points for `@developer` to approve:**

1. **Scope.** Overload warnings enter Phase 1, limited to absolute maximums (agreed in chat on 2026-12-24). `docs/Proposal.md` does not list them, so its section 8 gets one line.
2. **Approved tests that change**, all because the amplifier becomes an LM358 or the protocol grows:

   | Test | Today | After |
   | :--- | :--- | :--- |
   | `OutputIsLimitedByItsSupplies` | 8.5 to 9 V on both sides | 7.5 to 8 V above, -8 to -8.5 V below |
   | `OutputCurrentComesFromTheSupplyThatDrivesIt` | 5 mA and 0 mA | 5.35 mA and 0.35 mA |
   | `LoadLowersASupplyWithInternalResistance` | 8.5 V | 8.46 V |
   | `IdealAmplifierHasTheExactGain` | five ideal parameters | the same result, with the new output parameters also ideal |
   | `OpAmpHasTwoMillivoltsOfOffset` and the `op_amp` rows of the shipped parameters | values of four different parts | values of the LM358 |
   | `ControlProtocolTests` | version 3 | version 4 |
   | `ShippedComponentCanvasTests` and `ComponentMenuTests` | 19 components | 25 components |

3. **PMOS part.** `pmos` takes the limits of the BS250P, the one sold today: 45 V instead of the 60 V of an older BS250. Its on-resistance stays at 3.6 Ohm, although that part only guarantees 14 Ohm.
4. **Ownership (`AGENTS.md` section 1).** `@claude` does the format, models, worker and session. `@antigravity` does the symbols, labels, panel entries and warning display, requested through `docs/sync/`.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `contracts`: optional part data in the component descriptor.
- `library`: LM358, AD620, colored LEDs, breakdown, ratings and validation of the new fields.
- `schematic`: limits of a circuit and default values of missing parameters.
- `sim`: detection of overloads in the worker and its message.
- `session`: overloads of a run and their event.
- `ui`: twenty-five components in the library panel.
- `ui/components-and-editing`: display of overloads, and symbols of the new components.

## Impact

* **Code:** `specs/schemas/component.json`, `assets/library/`, `modules/{contracts,library,schematic,sim,session,ui}` and `tests/real_components/`.
* **Protocol:** `start` gains the limits, the worker gains the message `overload`, and the version goes from 3 to 4.
* **Dependencies:** none.
* **Licenses:** no vendor model is copied. Every value is our own fit to data-sheet figures, and its origin is recorded in the descriptor.
* **Existing circuits:** those with `op_amp` change as described above. The rest keep their values.
