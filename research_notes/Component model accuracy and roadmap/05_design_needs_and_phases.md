# Design needs and phases: from simulated schematic to working PCB

Conventions. "Opened" means the document text was read, not a search summary. Papers marked (abstract) were read only as an abstract in a literature database. Local files are paths from the repository root; `P:n` is line n of `docs/Proposal.md`. Inferences are kept apart and are mine. Source hosts that belong to commercial EDA vendors are flagged: use the evidence, do not name the vendor in project documents.

## 1. What has Phase 1 done, and what does it still lack?

### Takeaway
Five sprints are closed: simulation worker, first UI, base library, instruments. Of the Phase 1 scope in P:429, these are still missing: full ERC, undo/redo, project folder save/open, net labels and buses, the MCP server, CI and the AppImage. The component format holds no part identity, rating, tolerance, footprint, pad number, or model source and licence.

### Cited Findings
Done:
- Sprints 01, 01b, 02, 03 and 04 all have `status: done` — [boards](../../docs/backlog/sprints/)
- Isolated ngspice worker, batch and live runs, external inputs, pacing, Accurate and Real-time modes — [sim spec](../../openspec/specs/sim/spec.md)
- Canvas with placing, wiring, moving, deleting and parameter editing — [ui spec](../../openspec/specs/ui/spec.md), [canvas spec](../../openspec/specs/ui/canvas/spec.md)
- 19 descriptors: passives, sources, diode, LED, BJT, MOSFET, op-amp, switches, potentiometer, ground, two instruments — [assets/library](../../assets/library/)
- 2-channel oscilloscope with trigger and FFT, and multimeter — [instruments spec](../../openspec/specs/instruments/spec.md), [sprint 04](../../docs/backlog/sprints/sprint-04-instruments/board.md)

Missing against P:429:
- **ERC.** Compilation only rejects a circuit without ground, with only grounds, or with an unconnected pin — [schematic spec, "Circuits that cannot be simulated"](../../openspec/specs/schematic/spec.md). P:88 also promises shorts and invalid models, in real time.
- **Undo/redo, project files, MCP server, AppImage.** Listed as out of scope by sprints 02 and 03, and again by sprint 04 — [sprint 03 board](../../docs/backlog/sprints/sprint-03-component-library/board.md), [sprint 04 board](../../docs/backlog/sprints/sprint-04-instruments/board.md). A text search finds no "undo" in `modules/`, `apps/` holds only `zener` and `zener-spice-worker`, and there is no `modules/ai_bridge`.
- **Saving.** The application only loads a command file at startup through `--circuit` — [apps/zener/main.cpp](../../apps/zener/main.cpp)
- **Net labels and buses.** A circuit holds only `components` and `wires` — [circuit.json](../../specs/schemas/circuit.json)
- **CI.** P:412 plans GitHub Actions; `.github/` holds only `CODEOWNERS`.
- **Licence file.** P:323 lists `LICENSE`; none was found in the repository root.

Data format today:
- A descriptor has `id`, `pins` (name and position only), `parameters` (numbers only), `positive`, `model`, and optional control, light and instrument fields, with `additionalProperties: false` — [component.json](../../specs/schemas/component.json)
- A placed component stores `library_id` and numeric `parameters`, with no version — [circuit.json](../../specs/schemas/circuit.json). P:177 says a reference is "library ID + version"; `resolve(std::string_view libraryId)` takes no version — [IComponentResolver.hpp](../../modules/contracts/include/zener/contracts/IComponentResolver.hpp)
- P:176 already plans a mapping between symbol pins (multi-unit included), SPICE node order and footprint pads. It is not in the schema.
- One component per part number was considered and rejected for the base library: "it multiplies the files without adding behavior, and Phase 2 imports vendor models" — [design.md D1](../../openspec/changes/archive/2026-12-23-complete-base-library/design.md)

### Inferences
- The project format is not public yet, because saving does not exist. Adding fields now costs a schema edit; after users have saved files it costs a migration.
- Part data can be added without reopening the rejected decision: keep generic components and add optional part records that supply parameters, ratings and pins.

### Gaps
- Tests were not run. "Done" is taken from boards and specs.

## 2. Why do boards fail although the simulation passed?

### Takeaway
The best quantitative evidence found is one failure analysis (abstract only): 50 of the 100 most important board failures were design mistakes, and overstress and excess power made up 60% of the field failures. No rigorous study was found that splits board respins by cause such as footprint, pinout or layout.

### Cited Findings
**Overview**
- Thousands of board failures were collected over one year and the 100 most important were analysed: 50 came from common design errors. Categories: 25% overstressed components, 35% mistakes that increase power dissipation, 30% rule mistakes (pull-ups, resistor and capacitor values, supply match), 10% hardware faults that look like software. The author turned them into over 200 checkable rules — [Bot 2013, RAMS (abstract)](https://consensus.app/papers/details/w:d18dc308-2163-41e1-a513-3bfbc55166a2/?utm_source=claude_desktop)
- An industry questionnaire on power converters ranked power semiconductors as the most fragile parts, with environment, transients and heavy loads as the main stresses. The authors call it subjective — [Yang et al. 2011 (abstract)](https://consensus.app/papers/details/w:bfa3873d-36fb-4646-b92b-c7755a4e32bb/?utm_source=claude_desktop)
- A 2020 trade survey lists wrong electrical functions, noise, thermal failures, schematic errors, part obsolescence, layout changes and "footprint issues". It gives no percentages or sample size — [I-Connect007](https://iconnect007.com/article/125571/oops-i-did-it-again-survey-details-most-common-design-errors/125574/design)

**Tolerance and drift**
- "The probability of the output design from a competent circuit designer passing all WCA criteria was about 50% in 1991", described as based on the experience of design reviewers — [NASA PD-ED-1212](https://extapps.ksc.nasa.gov/Reliability/Documents/Preferred_Practices/1212.pdf)
- Under a constant 40% of rated voltage, all competing 0603 X7R 100 nF 50 V parts lost more than 20% of capacitance after 1000 h, counted after the immediate bias loss. The author is a manufacturer comparing itself with competitors — [Vishay 45263](https://www.vishay.com/docs/45263/timedepcapdrix7rmlccexptoconstdcbiasvolt.pdf)
- The immediate loss from DC voltage is larger than the long-term one; both must enter the design — [Würth ANP123](https://www.we-online.com/components/media/o800653v410%20ANP123b_EN.pdf)

**Decoupling and parasitics**
- A decoupling capacitor "must be included on every op amp IC package". Wires and PCB traces have 6 to 12 nH per cm; above 100 kHz most traces are inductive, not resistive. Some analog layout mistakes make the whole PCB unusable — [TI SLYT166](https://www.ti.com/lit/pdf/slyt166)
- Above its self-resonance a capacitor is inductive, so one 0.1 uF part does not decouple all frequencies — [TI SLYT166](https://www.ti.com/lit/pdf/slyt166)
- Decoupling is "one of the least understood topics in engineering" — [TI SLOA069, archived copy](https://web.archive.org/web/2022id_/https://www.ti.com/lit/an/sloa069/sloa069.pdf)

**Grounding and thermal**
- Continuous ground paths and gridding lower the impedance between supply and load and reduce noise; thermal reliefs should not be used on thermal vias because they block heat — [TI SLVA959B](https://www.ti.com/lit/an/slva959b/slva959b.pdf)
- Junction temperature computed from the data sheet RthJA gives "extremely erroneous values", because PCB design influences RthJA as strongly as anything else ("Strong (100%)") — [TI SPRA953D](https://www.ti.com/lit/pdf/spra953)

**Pinout** (the same package does not mean the same pin order)

| Part, TO-92 | Pin 1-2-3 | Source |
|---|---|---|
| 2N3904 | emitter, base, collector | [onsemi](https://www.onsemi.com/pdf/datasheet/2n3903-d.pdf) |
| BC547 | collector, base, emitter | [onsemi](https://www.onsemi.com/pdf/datasheet/bc546-d.pdf) |
| 2N7000 | source, gate, drain | [onsemi](https://www.onsemi.com/pdf/datasheet/nds7002a-d.pdf) |
| BS170 | drain, gate, source | [onsemi](https://www.onsemi.com/pdf/datasheet/mmbf170-d.pdf) |

- The surface-mount 2N7002 (SOT-23) is gate, source, drain, although it shares the 2N7000 data sheet — [onsemi](https://www.onsemi.com/pdf/datasheet/nds7002a-d.pdf)
- The onsemi 2N3904 and BC547 data sheets are stamped "Obsolete – View Replacements" — [2N3904](https://www.onsemi.com/pdf/datasheet/2n3903-d.pdf), [BC547](https://www.onsemi.com/pdf/datasheet/bc546-d.pdf). This covers that maker's version only.

### Inferences
- Power and rating checks attack the largest measured category (25% + 35%) and need no PCB module. This is the strongest argument for overload warnings in Phase 1 or early Phase 2.
- A generic "NPN" cannot have a correct footprint. Pin-to-pad mapping belongs to a part number and package, not to the symbol.
- Layout parasitics, grounding and copper area cannot be known from a schematic. Before Phase 3 the honest option is to say what the simulation leaves out.

### Gaps
- No reliable percentage was found for wrong footprints or pinouts. A "70% of new designs fail the first time" figure appears in a search result without method or source; do not use it.
- Bot 2013 full text was not opened, so product type and sampling are unknown.

## 3. What derating figures are published?

### Takeaway
NASA and ECSS agree closely: use about 50 to 60% of rated power, 75 to 80% of rated voltage, 75% of current and at most 110 °C junction (or 40 °C below maximum). They are space rules, so they fit as an optional "good margin" level, separate from the absolute maximum.

### Cited Findings

| Part and quantity | NASA EEE-INST-002 | ECSS-Q-ST-30-11C Rev.2 |
|---|---|---|
| Film resistor, power | 60% (other types 50%) | 50% |
| Resistor, voltage | 80% | 80% |
| Ceramic capacitor, voltage | 60% | 60%, falling to 40% at 110 °C case (read from a graph) |
| Solid tantalum, voltage | 50% to 70 °C, 30% at 110 °C | graph not transcribed; surge current 75% |
| Diode, reverse voltage | 70% | 75% |
| Diode, forward current | 50% | 75% |
| Diode, power | 50% | 50% |
| Regulator (breakdown) diode, power | 50% | 65% |
| BJT, voltage / current / power | 75 / 75 / 60% | 75 / 75 / 65% (emitter-base voltage included) |
| MOSFET, VDS / VGS | 75 / 60% | 80 / 75% |
| Linear IC, supply / output current | 80 / 80% | 90 / 80% |
| LED, forward current / reverse voltage | not checked | maker's value or 50% / 75% |
| Junction temperature | 80% of maximum; discretes also ≤125 °C or 40 °C below maximum | 110 °C or 40 °C below maximum, whichever is lower |

- Sources — [EEE-INST-002, Table 4 of each section](https://nepp.nasa.gov/docuploads/FFB52B88-36AE-4378-A05B2C084B5EE2CC/EEE-INST-002_add1.pdf); [ECSS Rev.2, Tables 6-1, 6-13, 6-14, 6-21, 6-25, 6-26, 6-35, 6-36, 6-43](https://ecss.nl/wp-content/uploads/2022/07/ECSS-Q-ST-30-11C-Rev.2(23June2021).pdf)
- NASA capacitor derating applies to DC plus peak ripple, and low-voltage uses (<10 V) of the listed ceramic styles need parts rated at least 100 V — [EEE-INST-002](https://nepp.nasa.gov/docuploads/FFB52B88-36AE-4378-A05B2C084B5EE2CC/EEE-INST-002_add1.pdf)
- A shorter NASA table, taken from MIL-STD-975: capacitors 60% V, resistors 60% W, semiconductors 50% W, 75% V, 110 °C; microcircuits 80% supply, 75% W, 100 °C; relays and connectors 50% I. It names MIL-HDBK-217 as the way to quantify stress against failure rate — [NASA PD-ED-1201](https://extapps.ksc.nasa.gov/Reliability/Documents/Preferred_Practices/1201.pdf)
- Exceeding Maximum Ratings "may damage the device" and functionality "should not be assumed" — [onsemi 2N3904](https://www.onsemi.com/pdf/datasheet/2n3903-d.pdf)
- 2N3904: 625 mW at 25 °C ambient, less 5 mW/°C above; RthJA 200 °C/W — [onsemi 2N3904](https://www.onsemi.com/pdf/datasheet/2n3903-d.pdf)

### Inferences
- Two thresholds per rating are enough: over the absolute maximum (error) and over the derated value (caution). Store only the data-sheet rating per part; the derating profile is one shared table.
- Ratings needed: maximum voltage per pin pair, continuous and peak current, power at a reference temperature, power slope or RthJA, maximum junction temperature. RthJA must carry its test condition, and any result must be shown as an estimate (section 2).

### Gaps
- EEE-INST-002 has a successor, NASA-STD-8739.11, according to a search result; it was not opened. MIL-HDBK-217 was not opened either.
- No published derating rule for hobby or classroom circuits was found.

## 4. How should tolerance be analysed?

### Takeaway
Three standard methods exist: extreme value (EVA), root-sum-square (RSS) and Monte Carlo. EVA needs only minimum and maximum values, so it is the cheapest first step; Monte Carlo needs a distribution per parameter and many batch runs.

### Cited Findings

| Method | Needs | Result | Limits |
|---|---|---|---|
| EVA | limits and direction of sensitivity | worst minimum and maximum | most pessimistic |
| RSS | standard deviations and sensitivities | mean and deviation | assumes normal result and constant sensitivity |
| Monte Carlo | distribution of each parameter | histogram | needs computing time; most realistic |

- Table contents — [NASA PD-ED-1212](https://extapps.ksc.nasa.gov/Reliability/Documents/Preferred_Practices/1212.pdf)
- "If circuit passes EVA, it will always function properly"; EVA is the "best initial WCCA approach". Bias effects (temperature) add algebraically, random effects add as root-sum-square. A 1200 uF example ends at 355 to 1817 uF — [System Reliability Center](https://s3vi.ndc.nasa.gov/ssri-kb/static/resources/wcca.pdf)
- NASA recommends EVA for hardware that cannot be serviced; RSS and Monte Carlo are acceptable for serviceable equipment — [NASA PD-ED-1212](https://extapps.ksc.nasa.gov/Reliability/Documents/Preferred_Practices/1212.pdf)
- ngspice can do Monte Carlo with a control script: random functions, `alter` and a loop of analyses; the shipped example varies L and C by 10% and measures bandwidth — [ngspice example (unofficial mirror)](https://raw.githubusercontent.com/imr/ngspice/master/examples/Monte_Carlo/MonteCarlo.sp)
- P:208 plans "several simulations or sweeps in parallel" in batch mode; neither tolerance nor Monte Carlo appears in the Proposal.

### Inferences
- Fits Phase 2 on top of batch analyses: Zener can generate the varied netlists itself and run them in parallel workers, with a recorded seed for repeatable results.
- `parameters` are plain numbers today, so tolerance needs a place in the schema: minimum, typical and maximum, plus an optional distribution. It should be optional, so existing files stay valid.
- A light Phase 1 option: let the user pick minimum, typical or maximum of critical parameters (transistor gain, MOSFET threshold, LED voltage).

### Gaps
- The full handbook CRTA-WCCA (DTIC ADA278216) could not be downloaded. The ngspice website and manual returned HTTP 403.

## 5. How do open tools link symbol, model, pins and footprint, and what does KiCad's ERC check?

### Takeaway
KiCad stores the simulation link as text fields on the symbol (`Sim.Device`, `Sim.Type`, `Sim.Pins`, `Sim.Params`, `Sim.Library`, `Sim.Name`) and maps symbol pins to model pins explicitly. Its ERC rests on an electrical type for every pin, which Zener's format lacks.

### Cited Findings
**Linking**
- Field names in source: `Sim.Device`, `Sim.Type`, `Sim.Pins`, `Sim.Params`, `Sim.Library`, `Sim.Name`, plus older `Spice_*` names — [KiCad sim_model.h](https://gitlab.com/kicad/code/kicad/-/raw/master/eeschema/sim/sim_model.h)
- "Simulation models may have their pins numbered differently than the corresponding symbol", with diodes and op-amps as examples. The mapping is edited in a Pin Assignments tab, and mistakes cause erroneous results — [KiCad 9 Schematic Editor](https://docs.kicad.org/9.0/en/eeschema/eeschema.html)
- Model files may be linked by path or embedded in the schematic. KiCad ships no SPICE models of specific commercial devices — [KiCad 9 Schematic Editor](https://docs.kicad.org/9.0/en/eeschema/eeschema.html)
- Symbols can be excluded from simulation, BOM or board separately — [KiCad 9 Schematic Editor](https://docs.kicad.org/9.0/en/eeschema/eeschema.html)

**ERC** (development source, so some checks are newer than version 9)
- Connections: pin not connected; input not driven; power input not driven; label not connected; unconnected wire end; "no connection" flag on a connected pin; ground pin not on a ground net — [erc_item.cpp](https://gitlab.com/kicad/code/kicad/-/raw/master/eeschema/erc/erc_item.cpp)
- Conflicts: incompatible pin types, duplicate references, one bus or net with two names, units of a symbol with different values or footprints — [erc_item.cpp](https://gitlab.com/kicad/code/kicad/-/raw/master/eeschema/erc/erc_item.cpp)
- Links: SPICE model issue, footprint link issue, footprint not matching the filter, and pin-map checks (pad does not exist, connected pin without pad, two pins on one pad). The pin-map checks are absent from the 9.0 branch — [master](https://gitlab.com/kicad/code/kicad/-/raw/master/eeschema/erc/erc_item.cpp), [9.0](https://gitlab.com/kicad/code/kicad/-/raw/9.0/eeschema/erc/erc_item.cpp)
- Pin conflicts use a 12 x 12 matrix of types: input, output, bidirectional, tri-state, passive, free, unspecified, power input, power output, open collector, open emitter, no-connect. Output to output and power output to power output are errors by default — [erc_settings.cpp](https://gitlab.com/kicad/code/kicad/-/raw/master/eeschema/erc/erc_settings.cpp)
- "ERC is imperfect"; its quality depends on the declared pin properties. Severity can be changed and single violations excluded — [KiCad 9 Schematic Editor](https://docs.kicad.org/9.0/en/eeschema/eeschema.html)

### Inferences
- Zener's descriptor already names pins inside the SPICE text (`{pin.collector}`), so the symbol-to-model link is safe for built-in parts. What is missing is pad numbers and electrical type.
- Using the same twelve pin types would let the Phase 2 symbol importer (P:189) keep the information instead of dropping it.
- Useful extra ERC rules for a simulator, not found in the KiCad list: ideal source loops, capacitor-only nodes without a DC path, and op-amp supply pins reversed.

### Gaps
- ngspice's own pin-order documentation could not be opened (HTTP 403).

## 6. May vendor SPICE models be redistributed in a GPLv3 project?

### Takeaway
None of the four vendor terms read allows shipping models under GPLv3. Safe path: ship only models written by the project from data-sheet values, and let users import vendor files themselves. This is a reading of the texts, not legal advice.

### Cited Findings

| Vendor | What the text says | Bundle in Zener? |
|---|---|---|
| Analog Devices | Copies may be included "with any software you sell or distribute", but without changes other than comments. Models may not be sold, loaned or licensed outside the company. Third-party models "may not be redistributed" — [licence, archived 2026-02-07](http://web.archive.org/web/20260207054335/https://www.analog.com/jp/license/spice-models.html) | Unmodified copy allowed by its text; not under GPL terms |
| ROHM | "Not authorized to sell, loan, rent, lease, redistribute or license this SPICE Model, in whole or in part, or in modified form" — [licence](https://micro.rohm.com/en/spice-models) | No |
| Wolfspeed | For own use; "may not be distributed outside your organization"; only to evaluate its products — [licence](https://go.wolfspeed.com/diodeModel) | No |
| Texas Instruments | The LM358/LM2904 model file states only "Copyright 2018 by Texas Instruments Corporation", with no licence — [SNOM268](https://www.ti.com/lit/zip/SNOM268). Site terms send software without its own terms to a default agreement — [terms of use](https://www.ti.com/legal/terms-conditions/terms-of-use.html). That agreement grants no right "to distribute the licensed materials to any third party" and forbids combining them so that open-source terms apply — [SSZO061](https://www.ti.com/lit/SSZO061) | No, if the default agreement covers model files |

- GPLv3 forbids "further restrictions" on the rights it grants (sections 7 and 10) — [GPLv3](https://www.gnu.org/licenses/gpl-3.0.html) (text read from the local Debian copy)
- KiCad developer list, 2019: without compatible licences or clean-room versions "there is no way" to include vendor models — [thread](https://lists.launchpad.net/kicad-developers/msg41860.html)
- A public collection of SPICE models licenses only its scripts under GPL3; its author states "I do not own any license for the files" of models — [README](https://raw.githubusercontent.com/kicad-spice-library/KiCad-Spice-Library/master/README.md)
- KiCad symbols and footprints are CC-BY-SA 4.0 with an exception for designs. A redistributed collection keeps that licence and its attribution — [KiCad licence](https://www.kicad.org/libraries/license/)
- Adaptations of CC-BY-SA 4.0 material may be licensed under GPLv3, one way only — [Creative Commons](https://creativecommons.org/share-your-work/licensing-considerations/compatible-licenses/)

### Inferences
- **Check the shipped models now.** `design.md` D1 gives the diode origin as "Nexperia 1N4148 model" and the BJT origin as "Published 2N3904 and 2N3906 models". Nexperia's terms could not be read, and the publisher of the 2N3904 values is not named. Refitting from data-sheet curves removes the doubt.
- Whether bare parameter values are protected by copyright is a legal question not settled here.
- An imported model stored in `models/` (P:173) travels when a project is shared. Store its source and licence, and warn on export.

### Gaps
- Not verifiable: Nexperia (HTTP 403), onsemi (page gave no licence text), Microchip (HTTP 403), Diodes Inc. (HTTP 404), Infineon (HTTP 404).
- Whether TI treats model files as "Software" is not stated in the file. Ask the vendor before relying on either reading.

## 7. What does the PCB phase need?

### Takeaway
The Proposal already chooses IPC-2152 (P:220), DRC, Gerber, Excellon and BOM (P:224-225). It does not mention the bare-board netlist, pick and place, creepage, schematic parity or parasitics extraction.

### Cited Findings
**Trace width**
- IPC-2221: `I = K · ΔT^0.44 · (W·H)^0.725`, K = 0.048 external and 0.024 internal, W and H in mils. Valid to 35 A external or 17.5 A internal, 100 °C rise and 400 mil — [KiCad 9.0 calculator](https://gitlab.com/kicad/code/kicad/-/raw/9.0/pcb_calculator/tracks_width_versus_current_formula.md)
- IPC-2152 fit: `ΔT = K · I^a · W^b · Th^c`; external K=215.3, a=2, b=-1.15, c=-1; internal 1 oz K=200, a=1.9, b=-1.10, c=-1.52. It "superseded the older IPC-2221 charts in 2009", and internal traces cool about as well as external ones — [KiCad development source](https://gitlab.com/kicad/code/kicad/-/raw/master/pcb_calculator/tracks_width_versus_current_formula.md)
- The former leader of the IPC-2152 task group says the IPC-2221 internal curve came from traces removed from the board and tested in free air, that IPC-2152 is "still very conservative", and that it was tested only up to about 20 A in steady state — [interview; host is a commercial EDA vendor](https://resources.altium.com/p/ipc-2221-vs-2152-truth-about-pcb-trace-current-ratings)
- Via capacity at 10 °C rise, 1 oz: 0.55 A for 8 mil, 0.84 A for 12 mil, 1.1 A for 16 mil — [TI SLVA959B, Table 3-1](https://www.ti.com/lit/an/slva959b/slva959b.pdf)

**Thermal**
- 70 to 95% of chip heat leaves through the test board in still-air RthJA tests, and the board type alone changes RthJA by up to 50% — [TI SPRA953D](https://www.ti.com/lit/pdf/spra953)

**Design rule checks in KiCad** — [drc_item.cpp](https://gitlab.com/kicad/code/kicad/-/raw/master/pcbnew/drc/drc_item.cpp)
- Electrical: shorts, clearance, creepage, crossing tracks, missing connections, edge and hole clearance, track width.
- Manufacture: annular width, hole size, copper slivers, solder mask bridges, courtyard overlap, silkscreen, isolated copper, incomplete thermal reliefs.
- Schematic parity: missing, extra or duplicate footprint, and pad net different from the schematic.

**Outputs**
- KiCad produces Gerber, Excellon drill, placement files (centre and rotation), IPC-D-356 netlist, BOM, IPC-2581 and ODB++. It recommends generating the BOM from the schematic — [KiCad 9 PCB Editor](https://docs.kicad.org/9.0/en/pcbnew/pcbnew.html)
- A Gerber file with attributes is X2, without them X1. Attributes can carry pad function, component pin and net name, and the netlist "dramatically increases the security" of the transfer to fabrication — [Gerber specification 2024.05](https://www.ucamco.com/files/downloads/file_en/456/gerber-layer-format-specification-revision-2024-05_en.pdf)

### Inferences
- Computed from both formulas (1 oz = 1.378 mil, 10 °C rise):

| Current | 2221 external | 2221 internal | 2152 external | 2152 internal |
|---|---|---|---|---|
| 1 A | 11.8 mil | 30.8 mil | 10.9 mil | 9.8 mil |
| 3 A | 53.8 mil | 140.0 mil | 73.8 mil | 65.2 mil |

- The older formula is not always the safer one: at 3 A external it gives a narrower trace. Name the method beside every result, and test the calculator against these figures.
- P:225 says "Gerber RS-274X"; writing X2 attributes from the start is cheap if nets, pins and references are already in the board model.
- Simple first parasitics: trace resistance from geometry and 6 to 12 nH/cm (section 2), added as optional elements to the netlist. Field-solver extraction is out of reach for Phase 3.

### Gaps
- IPC-2221, IPC-2152, IPC-D-356 and the safety standards for creepage are paid documents and were not opened. Clearance and creepage figures must be taken from them before implementing.

## 8. Does simulation help or mislead students?

### Takeaway
Combining simulation with real circuits gives the best results in most studies. Simulation alone roughly matches hands-on work for concepts, but results on practical and measurement skills are mixed.

### Cited Findings (abstracts only)
- Meta-analysis, 88 studies and 2798 participants: the combination of physical and graphical tools appears most beneficial — [Tselegkaridis 2023](https://consensus.app/papers/details/w:f39c9deb-4596-4789-af12-74603ceeef9f/?utm_source=claude_desktop)
- 66 pupils: the combination beat either one alone; simulation and laboratory did not differ — [Jaakkola 2008](https://consensus.app/papers/details/w:f1a07dea-37ef-40f3-8d5c-18f51e12f58e/?utm_source=claude_desktop)
- 50 pupils: even with explicit guidance, simulation alone did not reach the combination — [Jaakkola 2010](https://consensus.app/papers/details/w:2604186c-d932-4cdf-95df-a52aac8d2a03/?utm_source=claude_desktop)
- 152 undergraduates on op-amp circuits: the hands-on group outperformed the one using a SPICE-based simulator (p = 0.003) — [Tokatlidis 2024](https://consensus.app/papers/details/w:adcc9c9a-c84e-4730-9c4f-c797fc45b4a6/?utm_source=claude_desktop)
- 40 students: seven simulated plus two physical labs beat seven physical labs in written tests, with equal time to finish a new physical lab — [Campbell 2002](https://consensus.app/papers/details/w:e265b857-7397-4abd-a266-478795bceb0d/?utm_source=claude_desktop)
- 194 undergraduates: for complex circuits virtual work helped more, because only it showed the current flow — [Zacharia 2014](https://consensus.app/papers/details/w:044621da-2d7b-4fc2-9b9c-b346b2ea8126/?utm_source=claude_desktop)
- 53 students debugging a breadboard with four planted faults: 42% finished; 38% used random tinkering — [Kinsel 2024](https://consensus.app/papers/details/w:36361109-23d5-46fc-9f23-b946eedd59bf/?utm_source=claude_desktop)

### Inferences
- Showing current flow has direct support (Zacharia 2014). Fault injection (open, short, reversed part) would address the debugging weakness; it is a later idea, not in the Proposal.
- Export of a parts list and pin diagram helps the step from simulation to the real circuit, which is where the evidence shows the gain.

### Gaps
- No study was found that measures harm from wrong component models. "Misleads" is therefore an inference, not evidence.

## 9. Needed capabilities by phase

### Takeaway
Five things should be decided in Phase 1 because they enter the saved format or the component descriptor: part identity, ratings, tolerance, pins (number, type, pad) and model provenance, plus a format version. Most calculations can come later.

### Cited Findings
"Planned" refers to `docs/Proposal.md`. Evidence points to the sections above.

| Id | Capability | Evidence | Phase | Planned? | Depends on |
|---|---|---|---|---|---|
| N1 | Part record: part number, maker, package, data-sheet link, lifecycle | §2 pinouts, obsolescence | 1 format, 2 content | No | – |
| N2 | Ratings per part | §2 (60% stress or power), §3 | 1 format | No | N1 |
| N3 | Tolerance or min/typ/max per parameter | §4 | 1 format, 2 use | No | N1 |
| N4 | Pin number, electrical type, unit and pad map | §2, §5 | 1 format | Mapping yes (P:176); electrical type no | N1 |
| N5 | Model source, licence and origin of values | §6 | 1 | No | – |
| N6 | Library version saved with each component, format version in the project | §1 | 1 | Yes (P:177, P:169) | – |
| N7 | Full ERC: pin conflicts, undriven power, shorts, duplicate references, invalid model | §5 | 1 | Yes (P:88, P:182) | N4 |
| N8 | Overload warnings against maximum ratings during simulation | §2, §3 | 1 (proposal) | No; power metric is Phase 2 (P:219) | N2 |
| N9 | Undo, project save/open, net labels, MCP, CI, AppImage | §1 | 1 | Yes (P:429, P:412) | N6 before save |
| N10 | Derating profile and stress report | §3 | 2 | No | N2, N8 |
| N11 | EVA, then Monte Carlo and RSS | §4 | 2 | No; parallel sweeps yes (P:208) | N3, batch analyses |
| N12 | Temperature of the circuit and simple junction estimate | §2, §3 | 2 | "Basic thermal estimation" (P:220) | N2 |
| N13 | Model import with pin binding and licence notice | §5, §6 | 2 | Import and wizard yes (P:189); licence no | N4, N5 |
| N14 | Capacitor ESR, ESL and DC-bias loss; decoupling reminder | §2 | 2 | No | N1, N7 |
| N15 | BOM from the schematic | §7, §8 | 2 (proposal) | BOM in Phase 3 (P:225) | N1 |
| N16 | Footprint import, ECO, schematic parity check | §2, §7 | 3 | Import and ECO yes (P:223, P:92); parity not named | N4 |
| N17 | DRC with clearance, creepage, mask, courtyard, annular ring | §7 | 3 | DRC and clearance yes (P:224); rest not named | N16 |
| N18 | Trace and via width by IPC-2152 | §7 | 2 calculator, 3 rule | Yes (P:220) | – |
| N19 | Gerber X2, Excellon, IPC-D-356, pick and place | §7 | 3 | RS-274X, Excellon and BOM yes (P:225); rest no | N1, N16 |
| N20 | Trace resistance and inductance back into simulation | §2, §7 | 3 or later | No | N16, batch analyses |
| N21 | Board thermal analysis, field-solver parasitics | §2, §7 | Later | No | N17 |

### Inferences
**Decide in Phase 1, before the first public save format:**
1. Add optional `part`, `ratings`, `tolerance` and `provenance` blocks to the component schema. Generic passives leave `part` empty; a warning says that a generic part has no ratings.
2. Give every pin a stable identifier separate from its display name, plus a number, an electrical type and a unit. Keep the pad map in the part record, because it changes with the package.
3. Save the library version and a copy of the descriptor in the project, so that a library update never changes an old circuit.
4. Ship only models whose values the project can trace to a data sheet; record it in `provenance`.
5. Allow a separate "exclude" state for simulation, BOM and board, needed by ground, ideal sources and instruments.

**Suggested order:** N5 and N6, then N1 to N4 as a single schema change, then project save, ERC, and overload warnings.

**Illustrative descriptor extension** (a proposal, not an existing format; `typ` is the present model value, not a data-sheet figure):
```json
"part": { "number": "2N3904", "manufacturer": "onsemi", "package": "TO-92", "datasheet": "https://…" },
"ratings": { "vce_max": 40, "ic_max": 0.2, "power_max": 0.625, "tj_max": 150, "rth_ja": 200 },
"tolerance": { "current_gain": { "min": 100, "typ": 200, "max": 300 } },
"pads": { "emitter": "1", "base": "2", "collector": "3" },
"provenance": { "source": "fitted to data sheet", "license": "GPL-3.0-or-later" }
```

### Gaps
- N8 and N15 move work earlier than the Proposal, and N1 to N5 add scope. All need the developer's approval.
- No effort estimate was made.
