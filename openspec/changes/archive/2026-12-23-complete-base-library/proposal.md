# Proposal

## Why

The library has five of the seventeen components that `docs/Proposal.md` §3 lists for the MVP, so only LED circuits can be tried. Completing it lets the user build and test real circuits: filters, rectifiers, transistor stages, oscillators and amplifiers.

## What Changes

* **Twelve new components**, each a JSON descriptor. Defaults follow the typical values of a common real part, and every value can be edited:

  | Component | Pins | Editable values (defaults) |
  | :--- | :--- | :--- |
  | `capacitor` | 2 | capacitance (1 uF), leakage resistance (100 MOhm) |
  | `inductor` | 2 | inductance (1 mH), series resistance (1 Ohm) |
  | `ac_source` | 2 | amplitude (5 V peak), frequency (1 Hz), offset (0 V), internal resistance (0.1 Ohm) |
  | `pulse_source` | 2 | low (0 V) and high (5 V) voltage, high and low time (0.5 s each), internal resistance (0.1 Ohm) |
  | `diode` (1N4148) | 2 | saturation current, emission coefficient, series resistance, breakdown voltage |
  | `npn` (2N3904), `pnp` (2N3906) | 3 | current gain, saturation current, Early voltage, knee current |
  | `nmos` (2N7000), `pmos` (BS250) | 3 | threshold voltage, transconductance, drain resistance |
  | `push_button` | 2 | closed resistance (1 Ohm) |
  | `potentiometer` | 3 | total resistance (10 kOhm) |
  | `op_amp` | 5, with both supplies | open-loop gain, bandwidth (1 MHz), slew rate (0.5 V/us), input offset voltage, input and output resistance |

* **Real by default, ideal on demand:** each semiconductor follows its textbook equation plus the effects of a real part, and every effect can be edited until the ideal behavior remains.
* **Potentiometer operation:** a new command `set_wiper` with a position from 0 to 1, an optional `wiper` field in the component descriptor, and the position of every potentiometer in the simulation query. During a run the user drags the potentiometer or presses the arrow keys.
* **Push button operation:** closed only while the mouse button or `Space` is held. It reuses `set_switch`.
* **Play switches the power on:** `dc_source` rises from 0 V to its value in the first 100 us. Without it a run starts already settled: the user never sees a capacitor charge, and symmetrical oscillators do not start.
* **Integration method:** the live netlist uses the Gear method instead of the trapezoidal one, which leaves a false oscillation on coils and transistor edges (`design.md`, D3).
* **Canvas and window:** a symbol for each component, leads for components with more than two pins, reference prefixes, value labels with units, and the components grouped in four menus, because seventeen buttons do not fit in the toolbar.
* **Reference text:** the user moves the text of a reference, such as `R1`, by dragging it, and edits it in the parameter dialog (`@developer`, 2026-12-23).

**Out of scope:**

* KiCad and SPICE model importers, symbol editor and vendor models (Phase 2).
* Library browser with search and preview, buses and net labels, ERC, *Undo/Redo*, project files, instruments and the MCP server.
* Selectable part numbers. One type per component, with editable values.

**Points approved by `@developer` on 2026-12-23:**

1. **Ownership (`AGENTS.md` §1).** The symbols, gestures and menus belong to `@antigravity`. `@claude` starts them in this change, and `@antigravity` adjusts them later.
2. **One approved test changes.** `NetlistCompilerTests.CircuitBecomesACompleteLiveNetlist` lists the exact netlist, and the Gear option adds one line to it. No other approved assertion is expected to change.
3. **One task card** for the whole change, `TASK-024`, in a new sprint 03.
4. **Semiconductor models.** They must follow both the ideal and the real behavior, and the op-amp must simulate its bandwidth.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `contracts`: command `set_wiper` and optional `wiper` field in the component descriptor, and optional `reference` and `reference_offset` in `set_parameters` and `reference_offset` in the component.
- `library`: complete MVP library, power-on of the DC source and behavior of each new component.
- `schematic`: integration method of the live netlist.
- `session`: potentiometer operation and its position in the simulation query.
- `ui`: symbols, component menus, and push button and potentiometer operation.

## Impact

* **Code:** `specs/schemas/{circuit,commands,component}.json`, `assets/library/`, `modules/{contracts,library,schematic,session,ui}` and `tests/real_components/`. The worker, the IPC protocol and `apps/zener` do not change.
* **Dependencies:** none.
* **Existing circuits:** `switched_led.json` keeps its settled values. Its source now takes 100 us to rise.
