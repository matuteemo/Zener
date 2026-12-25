# Proposal

## Why

The source list of an oscilloscope or a multimeter offers every net and every measurable current of the circuit, with names such as `V(R1.2, C1.1, Q1.base)`. In a circuit of normal size the user cannot find the point that they want to see. Test probes with a label let the user choose those points on the schematic, and the list can then offer only what the user connected.

## What Changes

* **Voltage probe.** It is placed on a pin or a wire and measures against ground, without loading the circuit.
* **Current probe.** It is clipped to a pin of a component with two pins. The current is positive when it enters the component through that pin.
* **Label.** Each probe has an automatic reference (`TP1`) and an optional label with free text (`V_out`, `output 1`), which replaces the reference wherever the probe is named.
* **Clean source list.** The oscilloscope and the multimeter offer the net wired to their own pin and the probes that measure something. The rest of the nets and currents leave the list. A pin without a wire shows `Not connected`.
* **Probes are free during a run.** They can be placed, moved, labeled and deleted while the simulation is running or paused. Everything else in the circuit stays locked.
* **Probes follow** the component or wire that they are on.

No existing circuit changes: a channel that already observes a net or a current without a probe keeps it, and the list shows it until the user chooses another source.

**Out of scope:**

* Current of transistors, potentiometers, amplifiers and instruments. Their models do not measure it.
* Voltage between two probes. The wired inputs of the instruments already measure between two points.
* The signal selector of the main graph, which keeps its complete list.
* Net labels, rotation of placed components, copy and paste, and buses. They belong to a later change.

**Points for `@developer` to approve:**

1. **Scope.** `docs/Proposal.md` section 3 leaves voltage and current probes for Phase 2. This change moves both to Phase 1 and edits sections 3 (`zener-instruments`) and 8 to say so.
2. **Exception to the locked circuit.** Until now only the settings of the instruments could change during a run. Commands that name only probes are added.
3. **Approved tests that change**, because the list is different:

   | Test | Today | After |
   | :--- | :--- | :--- |
   | List of sources in `OscilloscopePanelTests.cpp` (line 238) | `Wired pin`, every net and every current | the wired net or `Not connected`, and the probes |
   | Lists of sources in `MultimeterPanelTests.cpp` (lines 142 and 146) | the same | the same, filtered by the function |

   Any other test of those two files that chooses a source from the list is adapted in the same way and shown before the code is written.
4. **Ownership (`AGENTS.md` section 1).** `@claude` does the formats, `schematic`, `instruments` and `session`. `@antigravity` does the canvas, the window and the panels, requested through `docs/sync/`.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `contracts`: probes in the circuit, their commands and the probe of a channel.
- `schematic`: placement, names, net and movement of the probes, and their absence from the netlist.
- `session`: probes as a source, and the exception to the locked circuit.
- `ui`: controls that place a probe.
- `ui/canvas`: placing, selecting and moving probes.
- `ui/components-and-editing`: drawing and labeling probes, and the gestures allowed during a run.
- `ui/instruments`: list of sources.

## Impact

* **Code:** `specs/schemas/{circuit,commands}.json` and `modules/{contracts,schematic,instruments,session,ui}`. `library` does not change.
* **Formats:** three new commands and only optional fields in the circuit, so every current circuit stays valid.
* **Simulation protocol:** no change.
* **Dependencies:** none.
