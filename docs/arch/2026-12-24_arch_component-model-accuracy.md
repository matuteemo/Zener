---
category: arch
date: 2026-12-24
author: claude
summary: Checks the shipped component models against real parts and proposes improvements for Phase 1 and later phases, with sources
status: draft
---

# Shipped models compute well but hide overloads

**Most earlier claims hold, but six needed correction, and the library is not yet a safe basis for building circuits without further checks.** The simulated figures were reproduced, and ordinary DC values are close to real parts: the diode is within about 20 mV of a typical curve. The danger lies in what the models leave out. No component reports an overload, transistors never break down, one LED stands for every color, and the op-amp runs at any supply voltage. The engine also has its own error: it damps resonances from about 3 kHz up, and the real-time mode erases them almost completely at 10 kHz.

**The proposal for Phase 1 is five work packages, in this order:** engine tolerances, component format, model corrections, limits with overload warnings, and the Phase 1 work already planned, with a few ERC additions. The format is urgent because projects cannot be saved yet: a new field costs a schema edit today and a migration later.

**Nothing in this report was measured on a physical part.** Real behavior comes from data sheets and manufacturer documents. This document is a draft: it proposes and approves nothing.

How to read the figures:

| Mark | Meaning |
| :--- | :--- |
| **G** | Guaranteed limit in a data sheet |
| **T** | Typical value in a data sheet |
| **Tc** | Read by eye from a typical curve, with an error of about 5 to 10 % |
| **SIM** | Simulated with the project's ngspice worker |
| **INF** | Our own calculation, fit or judgment |

`P:n` is line n of `docs/Proposal.md`. Numbers in brackets refer to the sources in section 10.

## 1. Thirteen claims hold and six needed correction

The six are C5, C8, C9, C10, C14 (its cause) and C18. The second half of C6 also changes. All model figures are SIM.

| Id | Verdict | Corrected statement | Source |
| :--- | :--- | :--- | :--- |
| C1 | Confirmed | Diode at 10 mA: 0.729 to 0.732 V in the model, about 0.735 V in a real part (Tc), 1 V maximum (G). It matches the typical curve, not only the limit. | [1] [2] |
| C2 | Confirmed | NPN gain of 201/198/175/115/81 at 0.1/1/10/50/100 mA is inside the limits (minimums 40/70/100/60/30, maximum 300 at 10 mA, G). The loss at low current is missing, and makers disagree on its size. | [3] [4] |
| C3 | Confirmed | At 10 mA/1 mA: VCE(sat) 0.087 V (max 0.2, G) and VBE(sat) 0.743 V (0.65 to 0.85, G). | [3] |
| C4 | Confirmed | NMOS on-resistance of 1.50 and 2.67 ohm is inside the limits, but 25 % and 48 % above typical (1.2 and 1.8 ohm, T). The maximum at 4.5 V is 5.3 or 6.0 ohm, depending on the sheet. | [5] [6] |
| C5 | **Imprecise** | 3.59 ohm matches one BS250 sheet from 1999 (3.5 T, 5 max). Another maker gives 9 T and 14 max. The BS250P sheet of 2019 gives 14 max and 45 V, not 60 V. "BS250" is not one part. | [7] [8] [9] |
| C6 | Confirmed for the model; real part corrected | The model has no breakdown. A 2N7000 is guaranteed to block 60 V and typically breaks down at 70 V. None of the seven MOSFET sheets searched gives an avalanche rating, so its survival cannot be stated. | [5] [10] |
| C7 | Confirmed | The model blocks 100 V. The 2N3904 guarantees 40 V. That is the voltage to warn at, not the one where a typical part breaks down. | [3] |
| C8 | **Wrong basis** | The effect is real, but **the 7 V was an assumption without a source**. Only the 6 V minimum is guaranteed. At 9 V the frequency error is a range, from none to about +23 %; at 12 V it is about +7 to +55 % for breakdowns of 10 to 6 V. No change at 5 V. | [3] [11] |
| C9 | **Imprecise** | An LM358 guarantees 3.5 V from 5 V **only for loads of 2 kohm or more**, and the claim used 1 kohm. The 4.8 V input is also **outside its input range**, which ends at 3.5 V. At 1 kohm, 3.5 to 3.6 V is typical (INF). An MCP6002 would reach about 4.8 V (Tc), so for that part the model's 4.55 V is pessimistic. | [12] [13] |
| C10 | **Imprecise** | Both figures are right, the generalization is not. The MCP6002 gives 23 mA (T) at 5.5 V. The LM358 gives 40 mA (T) and 60 mA (max), so the model's 50 mA is plausible for it. The real fault is that the model's limit is the supply divided by 100 ohm, so it grows with the supply. | [12] [13] |
| C11 | Confirmed | No quiescent current in the model. Per amplifier: LM358 0.35 mA T, 0.6 max; MCP6002 0.1 mA T, 0.17 max. | [12] [13] |
| C12 | Confirmed, better figures | Typical LED voltage: 1.85 V (red) to 3.3 V (InGaN green, blue, white). With 3.3 V and 100 ohm: 14.8 mA red, 4.0 to 4.4 mA InGaN, 11.3 mA shipped. These replace the earlier 14.3 and 2.7 mA, which rested on a search summary. | [14] [15] [16] |
| C13 | Confirmed | A threshold of 0.8 to 3.0 V (G) gives 191 to 13 mA. The higher value is near the 200 mA rating, and no sheet opened specifies the on-resistance at a 3.3 V gate. | [5] [17] |
| C14 | Confirmed effect, **cause corrected** | The 20 us step is the cause only up to about 3 kHz. From about 5 kHz ngspice shortens the step by itself, but its default error control stops at about 13 steps per period, where Gear still damps. The cause is Gear, loose error control and the 20 us limit together. | [18] [19], SIM |
| C15 | Confirmed | No component computes power or warns. Real limits are firm: 0.125 W for an 0603 resistor. | [20], repository |
| C16 | Confirmed | True of the models, but the omissions matter only for some parts: electrolytics, not small ceramics. The largest ceramic error, loss of capacitance with DC voltage, was not in the claim. | [21] [22] |
| C17 | Confirmed by reading | `OnResistanceMatchesTheDataSheet` expects 1.5 ohm, the value of the model; the sheet says 1.2 T and 5 max. `SaturationCurrentFollowsTheSquareLaw` checks the model's own equation. | Repository |
| C18 | **Understated** | The defaults mix four parts, not two: gain of the LM358, bandwidth and rail-to-rail output of the MCP6002, slew rate of the LM358B and offset of the LM358A. | [12] [13] |
| C19 | Confirmed | 25 pF against 60 pF (T) in one BS250 sheet and 30 pF (T) in another. The output capacitance is low in the NMOS too: 5 pF against 11 pF (T). | [7] [8] [5] |

**The earlier recommendations.** Physical limits, overload warnings and data-sheet tests are supported by the evidence. "Step adapted to the circuit" drops to second place, because tolerances do that work better (section 3). Named parts remain a decision for the developer (section 8).

## 2. What each component does in reality

### Diode: keep it

From 0.1 to 100 mA the model is 0 to 17 mV below the typical curve [2]. Leakage at 20 V is four times low (4.4 against 18 nA, Tc), and the 110 V breakdown is conservative (100 V minimum, G). It needs ratings (75 V, 300 mA, 500 mW [1]) more than parameters.

### Bipolar transistors: gain is too flat and nothing breaks down

| Behavior | Real part | Model | Change |
| :--- | :--- | :--- | :--- |
| NPN gain at 0.1 mA against 10 mA | 0.45 on one maker's curve, almost flat on another's (Tc) [3] [4] | Flat | Restore the published low-current term: `BF=416.4 ISE=6.734e-15 NE=1.259` [23] |
| PNP gain, 0.1 to 10 mA | About 110 to 138 (Tc) [24] | 183 to 162, so 17 to 66 % high | Add the same kind of term and lower `BF` |
| Emitter-base breakdown | Minimum 6 V NPN, 5 V PNP (G) [3] [24] | None | Diode from base to emitter with `BV` 6 or 5, plus a warning |
| Collector-emitter breakdown | Minimum 40 V (G) [3] | None | Warning at 40 V |
| Power | 625 mW, 200 °C/W [3] | Not computed | Warning |

- With the restored term, the NPN gives 96/133/160/130/100 at 0.1/1/10/50/100 mA (SIM), inside every guaranteed limit. The published sheet prints `Ise=6.734` with no unit; reading it as femtoamperes is our inference.
- `current_gain` would then stop being the gain that the user sees. The design document left the term out for that reason, so this reopens a decision.
- The manufacturer models opened have no breakdown either. Importing them would not solve this.
- Two sources explain the astable effect and place typical breakdown near 10 V [11] or between 5 and 10 V [25]. A patent says that it degrades the transistor [26]. The warning therefore matters as much as the frequency.

### MOSFETs: good as a low-current switch, wrong with a coil

| 2N7000 | Real part | Shipped | Trial VDMOS (our fit) |
| :--- | :--- | :--- | :--- |
| Current at 3 / 4 / 6 V gate | About 80 / 400 / 1270 mA (Tc) [5] | 109 / 483 / 1918 mA | 101 / 375 / 1209 mA |
| On-resistance at 10 / 4.5 V | 1.2 / 1.8 ohm (T) [5] | 1.50 / 2.67 ohm | 1.18 / 1.68 ohm |
| Output capacitance | 11 pF (T) [5] | 5 pF | 11.0 pF |
| Breakdown | 60 V min (G), 70 V (T) [10] | None | 70.3 V |

ngspice's own VDMOS model adds breakdown, output capacitance and conduction below the threshold in one `.model` line [27]. The fit runs in the project's worker, but its gate resistance, subthreshold slope and recovery time are placeholders. At a 3 V gate it is still about 26 % high.

**The notes give different peaks for the coil of C6**, and their set-ups may differ, so they must not be compared as one series:

| Origin | Without breakdown | With breakdown |
| :--- | ---: | ---: |
| Earlier claims, shipped model | 16 480 V | 60.2 V (60 V diode added) |
| Semiconductor note | 16 600 V (shipped model) | 70.3 V (VDMOS, 70 V) |
| Engine note | 12 929 V (VDMOS) | 60.5 V (VDMOS, 60 V) |

None of the unlimited values is physical. All three agree that a breakdown parameter sets the peak. **Breakdown must arrive with its warning**: otherwise a coil without a diode "works" at 70 V, and the user builds it.

### LED: one model cannot cover the colors

| LED | Real VF at rated current (T) | 3.3 V, 100 ohm (SIM) | 5 V, 220 ohm (SIM) |
| :--- | :--- | ---: | ---: |
| Shipped | - | 11.3 mA | 12.8 mA |
| Red [14] | 1.85 V at 20 mA | 14.8 mA | 14.5 mA |
| Green GaP [28] | 2.0 V at 10 mA | 12.6 mA | 13.4 mA |
| Green InGaN, white [15] [29] | 3.3 V at 20 mA | 4.0 mA | 8.9 mA |
| Blue [16] | 3.3 V at 20 mA | 4.4 mA | 9.0 mA |

For a blue or white LED at 3.3 V, the shipped model shows about 2.6 to 2.8 times the current. All parts are rated for 5 V in reverse and 25 or 30 mA. No sheet gives a breakdown voltage, so the right change is a warning above 5 V and no invented parameter.

### Op-amp: no real part behaves like it

| Test at 5 V | Shipped | MCP6002 candidate | LM358 candidate | Data sheet |
| :--- | ---: | ---: | ---: | :--- |
| 4.8 V in, 1 kohm to ground | 4.55 V | 4.80 V | 3.56 V | About 4.8 (MCP, Tc); 3.5 to 3.6 (LM358, INF) |
| Output shorted | 50 mA | 23 mA | 39 mA | 23 T [13]; 40 T [12] |
| 50 mV in, 1 kohm to +5 V | 0.45 V | 0.20 V | 0.82 V | LM358B 0.75 T at 1 mA [12] |
| Supply current, 2.5 V out, 100 kohm | 0.025 mA | 0.125 mA | 0.375 mA | Quiescent plus load |

- **Supply range.** The MCP6002 works from 1.8 to 6.0 V, with an absolute maximum of 7.0 V [13]. The tests run the op-amp at +/-9 V and expect more than 8.5 V at the output. An MCP6002 cannot take 18 V, and an LM358 would give about 7.65 V (INF). **No part in this study passes both conditions.**
- **Capacitive load.** The model overshoots 0.7 % with 500 pF (SIM). An MCP6002 has a phase margin of 45 degrees there [13], which means about 23 % in second-order theory (INF). The simulation hides instability.
- **Recognized practice.** The Boyle macromodel of 1974 already includes quiescent current, short-circuit current and swing limits [30]. The recent change that draws the output current from the supplies follows the better of the two classic designs.

The MCP6002 candidate needs three new defaults, one replaced line and one new line. The LM358 needs a different output stage, so it should be a second component. Both candidates were tested only in DC, a small step and one sine.

### Passives, switches and sources: defaults and ratings, not equations

| Component | Real part | Shipped | Change |
| :--- | :--- | :--- | :--- |
| Resistor | 0.10 to 1.0 W by chip size [20]; 0.4 W for a common leaded type [31] | No rating | Power rating. 100 ohm on 5 V takes 0.25 W |
| Electrolytic, 100 uF 25 V | Impedance up to 0.40 ohm at 100 kHz [32]; leakage limit 25 uA, or 1 Mohm [21] | No ESR; 100 Mohm | Electrolytic variant with ESR, leakage by value, polarity and voltage |
| Ceramic X7R, 4.7 uF 16 V 0805 at 12 V | 1.53 uF (T) [22] | 4.7 uF | Warning first, voltage-dependent model later |
| Inductor, 1 mH | 1.3 to 11.5 ohm, 0.10 to 0.31 A maximum [33] | 1 ohm, no limit | 2 ohm by default, current rating |
| Potentiometer, 10 kohm | 0.05 W for a small panel type [34], so 2.2 mA (INF) | No limit | Check the current on each side |
| Tactile switch | 0.1 ohm max, 50 mA, 5 ms bounce max [35] | 1 ohm, no limit | 0.1 ohm, current rating; bounce later |
| Batteries | CR2032 near 10 ohm [36]; AA near 0.25 ohm [36]; 9 V 1.8 to 3.05 ohm [37] [38] | 0.1 ohm: 30 A from a CR2032 | Presets |
| Function generator | 50 ohm [39] | 0.1 ohm | 50 ohm, or an ideal and a generator preset |

Reverse voltage on an electrolytic can open its vent or destroy it [40], so polarity is a safety matter. The fixed 100 Mohm and missing ESR are harmless for a 1 uF ceramic or film part.

### Instruments: the voltmeter is right, the ammeter is too good

The 10 Mohm voltmeter input matches a professional meter [41]. The 0.01 ohm shunt does not: the same meter drops 0.03 V/A, 1.8 mV/mA and 100 uV/uA by range [41], or 0.03, 1.8 and 100 ohm. On the microampere range, 5 mA costs 0.5 V, enough to stop a 3.3 V circuit.

The oscilloscope matches a 10x probe at DC but lacks its capacitance of up to 12 pF [42]. Its reference can float, while probe ground leads of mains-powered instruments must go to earth only [43]. A warning fits better than forcing the ground, because a battery-powered circuit is not shorted.

## 3. The engine loses resonances before the models matter

### Gear, tolerances and step act together

Amplitude of a 1 mH, 1 ohm resonance after 1 ms, where the exact value is 0.607 (SIM). Steps per period in brackets:

| Options | 1 kHz | 3 kHz | 10 kHz | 20 kHz |
| :--- | ---: | ---: | ---: | ---: |
| Gear, today | 0.607 (60) | 0.530 (20) | 0.187 (13) | 0.049 (12) |
| **Gear, today's real-time tolerance `reltol=1e-2`** | 0.607 | 0.530 | **0.003** (6) | **0.000** (3) |
| Gear `trtol=1` | 0.607 | 0.591 (33) | 0.539 (31) | 0.471 (30) |
| Gear `reltol=1e-4 trtol=1` | 0.607 (78) | 0.605 (72) | 0.599 (71) | 0.589 (71) |
| Gear `reltol=1e-5` | 0.606 (86) | 0.606 (82) | 0.601 (80) | 0.594 (80) |
| Trapezoidal | 0.606 | 0.613 (20) | 0.648 (8) | 0.650 (8) |

**Gear was still the right choice.** Artificial damping belongs to Gear and false ringing to the trapezoidal rule [18]. In the astable, trapezoidal produced 72 678 false direction changes against 123 with Gear (SIM). The accuracy checks behind that decision, at 159 Hz and 1 kHz, sit where Gear does not damp, so they could not show the problem.

### Tolerances beat a fixed smaller step

| Approach | Astable, points | Astable, speed | Resonance |
| :--- | ---: | ---: | :--- |
| 20 us, today | 52 000 per second | 7.8x real time | Damped from about 3 kHz |
| Fixed 1 us step | 1 001 000 per second | 0.5x | 0.605 to 0.607 up to 10 kHz, 0.575 at 20 kHz |
| `reltol=1e-4 trtol=1` | About 6 % more than today | Not timed | Error below 3 % up to 20 kHz |

Tolerances spend steps only where the signal moves. Published advice agrees: the maximum step should not normally control error, and `RELTOL` should [18]. The cost appears in fast resonances. At 71 steps per period, 10 kHz needs about 710 000 steps per simulated second, while this machine reached 300 000 to 680 000 in tiny circuits (INF). **Such circuits will run in slow motion**, which the sim spec already allows and reports.

One source conflicts with `trtol=1`: Kundert advises never below 2 and a tighter `reltol` instead [18]. ngspice itself uses 1 when its XSPICE devices are present [19]. `reltol=1e-5` avoids the conflict, but its cost was not measured.

A step limit taken from the circuit, 50 steps per period of the fastest source, is a sensible second barrier. No source was found that derives it automatically, so the rule is ours.

### The real-time mode removes the error control

The mode sets `reltol=1e-2` and allows steps of 100 us. In the astable that tolerance saved 1 % of the points and no time (0.28 against 0.26 s, SIM), while it destroys a 10 kHz resonance. The spec test uses an RC ladder, which cannot resonate, so it cannot detect this. By the sim spec, a tolerance set in the netlist wins over the relaxed one. Setting it in the netlist compiler would therefore correct both modes (from reading; not tested).

### ngspice can check overloads, but not alone

- The checks exist for diodes, bipolar transistors and VDMOS [19]. **The MOSFET model in use, LEVEL=1, has none**, and resistors have a voltage limit but no power limit.
- **The worker discards the messages.** They go to standard output, and the worker forwards only standard error. This explains why the semiconductor note saw no message.
- They compare instantaneous values, without pulse duration or average power. The warning counter is shared by a family of devices, so one transistor can silence the rest.
- Device power is available live, as in `.save @q1[p]`.

The better design streams power, voltage and current, and compares them with the ratings in project code. That gives averages and one state per component. ngspice's checks remain useful as a second opinion in batch tests.

### A vendor model can be wrong without an error

An expression with `LIMIT(V(a),0,3)` and 5 V at its input returns **0 V and no error** in this build. With `ngbehavior=psa` it returns the correct 3 V (SIM). `TABLE` and `VSWITCH` fail in both cases, because the build has no XSPICE. Nobody can import a model today, so this becomes a danger with the Phase 2 importer. That importer must set the mode and test every model.

### Four kinds of test answer different questions

1. Numerical: circuits with an exact solution, including a resonance.
2. Convergence: the same circuit with a tenth of `reltol`.
3. Model against data sheet: the conditions of one row, with its minimum and maximum.
4. Model against measurement: built circuits and an oscilloscope.

The project has mostly the first kind. Models are validated by comparing them with measurements in circuits like those of their real use [44], so **only the fourth kind supports "it behaves like the real one"**. Three manufacturers also write that simulation does not replace a bench test [13] [30] [45].

## 4. What a design simulator needs at this point

**Checks against ratings come first.** In a collection of board failures, 50 of the 100 most important came from common design errors. The categories were 25 % overstressed components, 35 % mistakes that raise power dissipation, 30 % rule mistakes and 10 % hardware faults that look like software [46]. This is one abstract, but it is the best figure found, and 60 % of it needs no PCB module.

**A part is more than a symbol.** Four transistors in the same package have four pin orders:

| TO-92 part | Pins 1-2-3 |
| :--- | :--- |
| 2N3904 [3] | emitter, base, collector |
| BC547 [47] | collector, base, emitter |
| 2N7000 [5] | source, gate, drain |
| BS170 [48] | drain, gate, source |

A generic "NPN" cannot have a correct footprint. The pad map belongs to a part number and package. The format has no part number, rating, tolerance, pad or model origin today.

**Margins separate a working circuit from a reliable one.** NASA and ECSS publish close figures: about 50 to 60 % of rated resistor power, 75 % of transistor voltage and current, and 60 % of ceramic capacitor voltage [49] [50]. They are rules for space hardware, so they suit an optional caution level below the absolute maximum.

**Typical values hide the spread.** Threshold runs from 0.8 to 3.0 V and gain from 100 to 300 within one part number. Extreme-value analysis needs only minimum and maximum values and is the recommended first method [51] [52].

**For education, simulation plus a real circuit works best.** A meta-analysis of 88 studies favors the combination [53]. With complex circuits, seeing the current flow helped [54]. In one op-amp study the hands-on group did better than the simulator group [55]. No study was found on harm from wrong models.

**Where the project stands.** Five sprints are closed: worker, first UI, library and instruments. From the Phase 1 scope (P:429, P:412), full ERC, undo, saving, net labels and buses, the MCP server, CI and the AppImage are still missing.

## 5. Phase 1: five packages, ordered by value against effort

Effort is a relative judgment; no estimate was made. The owner follows `AGENTS.md` section 1. Every package writes its tests first and waits for approval. Data-sheet tests belong to each package and are not a separate task.

### 1.1 Correct the engine tolerances (high value, small effort)

- **Evidence:** section 3. Wrong amplitudes appear with no message.
- **Changes:** set the tolerances in the netlist compiler, which also ends the relaxed tolerance of the real-time mode. If the tests still show loss, add the step limit from source frequencies.
- **Module and owner:** `schematic` (compiler) and `sim`. Claude.
- **Depends on:** nothing.
- **Verify:** resonance at 3, 10 and 20 kHz with amplitude and frequency limits, in both modes; the astable without false oscillation; a run with a tenth of `reltol`; live speed on the reference circuits.
- **Approval:** needed. `CircuitBecomesACompleteLiveNetlist` compares the exact options line, and the sim spec requires `1e-2` in real-time mode.
- **Proposal:** new. P:206 left the real-time mechanism open.

### 1.2 Extend the component format before saving exists (high value, medium effort)

- **Evidence:** section 4. There are no saved projects to migrate yet.
- **Changes:** optional blocks for part, ratings, tolerance, pads and provenance; for each pin a stable identifier, number, electrical type and unit; library version and a copy of the descriptor saved with the project. KiCad's twelve pin types [56] would let the Phase 2 importer keep that information.
- **Module and owner:** `specs/schemas`, `contracts`, `library`. Claude. The UI shows the data: Antigravity, through `docs/sync/`.
- **Depends on:** nothing. It must precede project saving.
- **Verify:** schema conformance tests; existing descriptors stay valid; a saved circuit does not change after a library update.
- **Approval:** needed (schema and scope, OpenSpec change).
- **Proposal:** partly planned: version (P:177, P:169) and pin mapping (P:176). Part, ratings, tolerance, provenance and electrical type are new.

### 1.3 Correct the models (high value, medium effort)

- **Evidence:** section 2. In order of value:
  1. LED colors: red, yellow, green, blue and white.
  2. Op-amp with the numbers, current limit and quiescent current of one real part.
  3. Both MOSFETs to VDMOS, after deciding which part the PMOS represents.
  4. Defaults: switch 0.1 ohm, inductor 2 ohm, generators 50 ohm, ammeter by range, 12 pF per oscilloscope channel, source presets and an electrolytic capacitor.
  5. Gain at low current for both bipolar transistors.
- **Module and owner:** `library`. Claude. New symbols and choices on the canvas: Antigravity.
- **Depends on:** 1.2 for provenance and part names; decisions 1 to 3 of section 8. Changes to numbers alone can go first.
- **Verify:** each test repeats the conditions of one data-sheet row and checks its limits. Measure convergence and live speed, because small resistances and 12 pF add short time constants.
- **Approval:** needed. These tests or requirements hold the present values:
  - `SaturationCurrentFollowsTheSquareLaw`, `OnResistanceMatchesTheDataSheet` and `CollectorCurrentIsTheBaseCurrentMultiplied`;
  - the op-amp tests at +/-9 V and the shipped-parameter tests;
  - the library spec, which fixes the current input of the multimeter at 10 mOhm.
- **Proposal:** the base library is planned (P:190). The corrections are new.

### 1.4 Add limits and overload warnings (highest value, larger effort)

- **Evidence:** the 60 % of section 4, and C6, C7, C8 and C15.
- **Changes:** one generic check of power, current and voltage against the ratings, with an error above the absolute maximum. Breakdown values enter the models together with it. Special cases: op-amp supply and input range, reversed electrolytic, LED above 5 V in reverse, overcurrent in the ammeter, oscilloscope reference away from ground.
- **Module and owner:** `library` (ratings), `sim` (streamed values), `session` (check and event). Claude. Display on the canvas: Antigravity.
- **Depends on:** 1.2; the MOSFET part of 1.3.
- **Verify:** a 100 ohm resistor of 0.125 W on 5 V warns; the coil without a diode stops near the breakdown voltage and warns; the astable at 9 V warns about the emitter-base voltage; circuits inside their ratings stay silent; the cost of the extra channels is measured.
- **Approval:** needed (scope). The power metric is in Phase 2 (P:219).
- **Proposal:** new.

### 1.5 Finish the planned scope, with additions to ERC (needed for the MVP, largest effort)

- **Evidence:** P:429, P:412 and P:88. Ideal supplies hide a missing decoupling capacitor, so only a rule can find it. An op-amp needs one per package [57].
- **Changes:** ERC, undo, saving, net labels and buses, MCP server, CI and AppImage, as planned. **Additions to ERC:** pin conflicts by electrical type, op-amp supply without a capacitor or reversed, more than 100 pF directly at an op-amp output [13], loops of ideal sources, and nodes with no DC path. The `LICENSE` file that P:323 lists is also missing.
- **Module and owner:** `schematic`, `session`, `ai_bridge`, CI: Claude. UI and `apps/zener`: Antigravity.
- **Depends on:** 1.2 before saving and before pin-type rules.
- **Verify:** one failing and one correct circuit per rule; saving and loading gives the same circuit.
- **Approval:** the usual one for each change. Only the added rules are new scope.
- **Proposal:** planned, except the added rules.

## 6. Later phases

### Phase 2: margins, imports and proof against real parts

| Package | Content and evidence | Module, owner | Depends on | Proposal |
| :--- | :--- | :--- | :--- | :--- |
| 2.1 Margins | Extreme-value runs, then Monte Carlo with a recorded seed [51]; temperature; derating and stress report [49] [50]. Junction temperature only as an estimate: the board changes RthJA strongly [58] | `sim`, `calc`; Claude | 1.2, batch analyses | Parallel sweeps (P:208) and basic thermal estimation (P:220) planned; the rest new |
| 2.2 Safe import | Syntax mode, a test circuit for every imported model, pin binding, and a notice with source and license. Decide XSPICE here | `library`, `sim`; Claude. Wizard: Antigravity | 1.2 | Import and wizard (P:189) and XSPICE (P:209) planned; mode, test and license new |
| 2.3 Finer physics | Ceramic DC bias, inductor saturation, switch bounce, current-limited supply, LM358 if not done before, op-amp output resistance for stability, temperature coefficients | `library`; Claude | 1.3 | New |
| 2.4 Bench proof | Build the astable, the coil switch-off and an amplifier, and compare them with the simulation. Parts list with pin diagram | `tests`, `library`; Claude. Measurements: developer | 1.3, 1.4 | New; BOM is in Phase 3 (P:225) |

The present ngspice build disables XSPICE, while P:209 relies on it for digital simulation. Phase 2 therefore needs a new build of the port in any case.

**Verification.** 2.1: a divider with 5 % resistors gives 47.5 to 52.5 %. 2.2: the `LIMIT` case gives 3 V or a clear error. 2.3: one data-sheet row per effect. 2.4: agreement within limits fixed before measuring. All four need developer approval; 2.2 may add a build option, and 2.4 needs parts and an oscilloscope.

### Phase 3: from circuit to board

| Package | Content and evidence | Module, owner | Depends on | Proposal |
| :--- | :--- | :--- | :--- | :--- |
| 3.1 Parts to pads | Footprints joined to the part record, and a parity check between schematic and board, as KiCad does [59]. Packages with two amplifiers | `pcb`, `library`; Claude | 1.2 | Import (P:223) and ECO (P:92) planned; parity new |
| 3.2 Rules and outputs | Creepage, solder mask, courtyard and annular ring; IPC-D-356 netlist and placement files; Gerber X2, whose netlist makes the transfer to the factory safer [60] | `pcb`; Claude | 3.1 | DRC (P:224), RS-274X, Excellon and BOM (P:225) planned; the rest new |
| 3.3 Trace width and parasitics | IPC-2152 with the method shown beside each result; trace resistance and 6 to 12 nH/cm [57] back into the simulation | `calc`, `pcb`; Claude | 3.1 | IPC-2152 (P:220) planned; parasitics new |

At 3 A on an external 1 oz trace with a 10 °C rise, the older IPC-2221 formula gives 53.8 mil and the fit of IPC-2152 gives 73.8 mil (INF, from the formulas in [61]). The older rule is not always the safer one. These two figures can test the calculator. The standards themselves are paid documents and must be obtained before implementing clearance or creepage. Phase 3 scope additions need developer approval.

### Phase 4 and later

The research found no reason to change Phase 4 (P:432). Later ideas, all new: board thermal analysis, parasitics from a field solver, battery discharge, and planted faults for teaching. In one study, only 42 % of 53 students finished debugging a breadboard with four faults [62].

## 7. What is already right and should be kept

- **The diode model**, the best in the library.
- **DC behavior of the NPN from 1 to 50 mA** and its saturation, inside every limit.
- **Gear integration.** Only its tolerances need to change.
- **The op-amp structure:** separate bandwidth and slew rate, and output current drawn from the supplies.
- **The 10 Mohm voltmeter and oscilloscope inputs**, and one reference shared by both channels.
- **The simple resistor** and the 100 Mohm leakage for small ceramic and film capacitors.
- **Descriptors as data.** Most corrections need no C++.
- **The isolated worker.** Parallel runs for tolerance analysis fit it without redesign.
- **"Real by default, ideal by editing"**, already recorded in the library design (D1).

## 8. Decisions for the developer

| # | Decision | Recommendation | Cost |
| :--- | :--- | :--- | :--- |
| 1 | Named real parts or generic ones | Generic passives. For semiconductors and op-amp, generic components plus optional part records, which respects the reasons behind D1 | More data to maintain. A generic part has no ratings, so it must say so |
| 2 | Which op-amp | MCP6002 now, as the closest fit; LM358 as a second component | The tests at +/-9 V must change with explicit approval. Circuits at 9 and 12 V have no valid op-amp until the LM358 exists. If those come first, start with the LM358, which is more work |
| 3 | Which PMOS "BS250" means | A part that can be bought today. For the BS250P: 45 V and up to 14 ohm | New fit, and the on-resistance test changes |
| 4 | Ideal or typical-real defaults | Typical-real, as D1 already states, with ideal values reachable by editing | Tests and requirements with the old values change; a 50 ohm generator surprises beginners unless the interface shows it |
| 5 | New schema blocks | Accept them now, all optional, in one change | One large OpenSpec change before saving |
| 6 | Tolerance settings | Start with `reltol=1e-4 trtol=1`, whose cost in the astable was measured. Compare it with `reltol=1e-5` in live mode before fixing it | Slow motion in resonances of about 10 kHz and above; one test and one spec requirement change |
| 7 | Overload warnings in Phase 1 | Yes, limited to the absolute maximum. Derating waits for Phase 2 | Delays the rest of the MVP and moves part of the power calculation earlier |
| 8 | Origin of the shipped values | Refit diode and transistors from data-sheet curves and record the origin | Some fitting work; removes the doubt described below |

**On licenses (a reading, not legal advice).** None of the four vendor terms read allows shipping models under GPLv3 terms. ROHM and Wolfspeed forbid redistribution [63] [64]. Texas Instruments' default agreement grants no right to distribute, if it covers model files [65]. Analog Devices allows unmodified copies, but not under the GPL [66]. The GPL does not accept added restrictions [67].

The shipped diode uses values from a Nexperia model whose terms could not be read. The transistor values match a published Fairchild model [23]. Whether bare parameter values are protected is a legal question that this research did not settle.

## 9. Limits of this evidence

**Not measured.** No physical part, no live-mode timing of the proposed tolerances, and no run of the proposed passive and source changes. Speed figures come from one computer in batch mode.

**Our own fits and judgments.** The VDMOS, LED and op-amp candidates; every value read from a curve; the priorities; the step rule; the ceramic ESR of about 10 mohm. The LM358 figure at 1 kohm is an interpolation.

**Single sources:**

- All LED data come from one maker, and the meter burden from one professional meter.
- The failure categories come from one abstract, without its sampling method.
- The DC-bias figures come from an archived article.
- The MCP6001 model was read in a third-party copy, not compared with the official file [68].

**Papers.** The board-failure paper and the education studies were read **only as abstracts**.

**Disagreements between sources or notes:**

- Two makers' curves disagree on the 2N3904 gain at low current.
- BS250 sheets disagree by a factor of about 2.6 to 2.8 in on-resistance.
- The coil peaks differ between notes (section 2).
- The resonance at 5 kHz is 0.322 in the earlier claims and 0.363 in the engine note. That note attributes it to how the amplitude is read.
- Three notes could not open the ngspice manual and one did. The statements here use that one: version 47+, while the build uses 45.2.

**Not opened:** the original Boyle paper; Kundert's book; the full worst-case handbook; IPC-2221, IPC-2152 and IPC-D-356; the USB specification; IEC 60062 and 60115; the license terms of Nexperia, onsemi, Microchip, Diodes Inc. and Infineon; the current LM358B model file.

**Not tested:** real vendor model files, changing tolerances during a run, diode self-heating, and op-amp candidates in oscillators, comparators or large circuits. No typical breakdown voltage of the 2N3904 was found in any sheet opened. A measured value of 8.7 V appeared only in a search summary and is not used as evidence.

## 10. Sources

Project files used: `docs/Proposal.md`, `AGENTS.md`, `assets/library/`, `specs/schemas/`, `openspec/specs/`, `tests/real_components/`, `modules/`, and the design of the base library in `openspec/changes/archive/2026-12-23-complete-base-library/design.md`. The ngspice 45.2 source was read locally. All web sources were accessed for the research notes of 2026-12-24.

1. Vishay, 1N4148 data sheet. <https://www.vishay.com/docs/81857/1n4148.pdf>
2. onsemi, 1N914 and 1N4148 data sheet. <https://www.onsemi.com/pdf/datasheet/1n914-d.pdf>
3. onsemi, 2N3903 and 2N3904 data sheet. <https://www.onsemi.com/pdf/datasheet/2n3903-d.pdf>
4. onsemi (Fairchild), 2N3904 and PZT3904 data sheet. <https://www.onsemi.com/download/data-sheet/pdf/pzt3904-d.pdf>
5. onsemi, 2N7000, 2N7002 and NDS7002A data sheet. <https://www.onsemi.com/pdf/datasheet/nds7002a-d.pdf>
6. onsemi, 2N7000/D data sheet. <https://www.onsemi.com/download/data-sheet/pdf/2n7000-d.pdf>
7. General Semiconductor, BS250 data sheet, 1999. <https://hippo.feld.cvut.cz/katalog/pdf/BS250.PDF>
8. Philips, BS250 data sheet, 1995. <https://www.logosfoundation.org/instrum_gwr/roro/Datasheets/BS250.pdf>
9. Diodes Inc., BS250P data sheet, 2019. <https://www.diodes.com/assets/Datasheets/BS250P.pdf>
10. Vishay, 2N7000 data sheet. <https://www.vishay.com/docs/70226/70226.pdf>
11. Nuts & Volts, Bipolar Transistor Cookbook, part 6. <https://nutsvolts.com/magazine/article/bipolar_transistor_cookbook_part_6>
12. Texas Instruments, LM358 family data sheet, SLOS068AB. <https://www.ti.com/lit/ds/symlink/lm358.pdf>
13. Microchip, MCP6001/2/4 data sheet, DS20001733L. <https://ww1.microchip.com/downloads/en/DeviceDoc/MCP6001-1R-1U-2-4-1-MHz-Low-Power-Op-Amp-DS20001733L.pdf>
14. Kingbright, WP7113SRD/D red LED data sheet. <https://www.kingbrightusa.com/images/catalog/SPEC/WP7113SRD-D.pdf>
15. Kingbright, WP7113ZGC green InGaN LED data sheet. <https://www.kingbrightusa.com/images/catalog/SPEC/WP7113ZGC.pdf>
16. Kingbright, WP7113QBC/D blue LED data sheet. <https://www.kingbrightusa.com/images/catalog/SPEC/WP7113QBC-D.pdf>
17. Microchip, 2N7000 data sheet. <https://ww1.microchip.com/downloads/en/DeviceDoc/2N7000-N-Channel-Enhancement-Mode-Vertical-DMOS-FET-Data-Sheet-20005695A.pdf>
18. Kundert and Clifford, Achieving Accurate Results With a Circuit Simulator (slides). <https://forum.qorvo.com/uploads/short-url/1TN852pxS4sfA1zyEOFwruEtIII.pdf>
19. ngspice manual, version 47+ (sections 11.1 and 11.5). <https://ngspice.sourceforge.io/docs/ngspice-manual.pdf>
20. Vishay, CRCW chip resistor data sheet. <https://www.vishay.com/docs/20035/dcrcwe3.pdf>
21. Nichicon, UVR electrolytic capacitor data sheet. <https://www.nichicon.co.jp/english/series_items/catalog_pdf/e-uvr.pdf>
22. Analog Devices, temperature and voltage variation of ceramic capacitors, archived. <https://web.archive.org/web/2024/https://www.analog.com/en/resources/technical-articles/temperature-and-voltage-variation-ceramic-capacitor.html>
23. Fairchild, 2N3904 data sheet with model parameters, university copy. <https://people.ece.cornell.edu/land/courses/ece4760/FinalProjects/s2007/aw259_bkr24/2N3904.pdf>
24. onsemi (Fairchild), 2N3906 and PZT3906 data sheet. <https://www.onsemi.com/pdf/datasheet/pzt3906-d.pdf>
25. Wikipedia, Multivibrator. <https://en.wikipedia.org/wiki/Multivibrator>
26. US patent 4025877A, multi-stage astable. <https://patents.google.com/patent/US4025877A/en>
27. ngspice, README.vdmos (source mirror). <https://raw.githubusercontent.com/deepin-community/ngspice/master/README.vdmos>
28. Kingbright, WP7113GD green GaP LED data sheet. <https://www.kingbrightusa.com/images/catalog/SPEC/WP7113GD.pdf>
29. Kingbright, WP7113QWC/D white LED data sheet. <https://www.kingbrightusa.com/images/catalog/SPEC/WP7113QWC-D.pdf>
30. Burr-Brown/Texas Instruments, op-amp macromodel comparison, SBOA027. <https://www.ti.com/lit/an/sboa027/sboa027.pdf>
31. Vishay, SFR25 leaded resistor data sheet. <https://www.vishay.com/docs/28722/sfr25.pdf>
32. Rubycon, YXF electrolytic capacitor data sheet (obsolete series). <https://www.rubycon.co.jp/wp-content/uploads/catalog-aluminum/YXF.pdf>
33. Bourns, RLB inductor data sheet. <https://www.mouser.com/datasheet/2/54/bourns_rlb-1159243.pdf>
34. Bourns, PTV09 potentiometer data sheet. <https://www.bourns.com/docs/Product-Datasheets/PTV09.pdf>
35. Omron, B3F tactile switch data sheet. <https://omronfs.omron.com/en_US/ecb/products/pdf/en-b3f.pdf>
36. Energizer, lithium coin cell manual. <https://data.energizer.com/wp-content/uploads/2026/05/Lithium-Coin-app-manual-0526.pdf>
37. Duracell, MN1604 (6LR61) 9 V battery data sheet. <https://hallaweb.jlab.org/tech/Detectors/public_html/manuals/data_sheets-manuals/D-F/D/duracell/MN1604.pdf>
38. Duracell, MN1604 (6LP3146) 9 V battery data sheet. <https://www.mouser.com/datasheet/2/490/Duracell_MN1604_6LP3146_US_CT1_6LP3146-2949769.pdf>
39. Keysight, EDU33210 function generator data sheet. <https://www.farnell.com/datasheets/3198741.pdf>
40. Nippon Chemi-Con, electrolytic capacitor technical note. <https://mouser.com/pdfdocs/ucc_electrolyticcapacitortechnicalnotes.pdf>
41. Fluke, 83V and 87V multimeter specifications. <https://www.farnell.com/datasheets/2830418.pdf>
42. Tektronix, TPP0100 probe instructions. <https://www.farnell.com/datasheets/2674384.pdf>
43. Tektronix, ABCs of Probes. <https://xdevs.com/doc/Tektronix/abc_Probes.pdf>
44. Berning and Hefner, IEEE Trans. Industry Applications 37(2), 2001, model validation. <https://tsapps.nist.gov/publication/get_pdf.cfm?pub_id=18838>
45. Linear Technology, AN48, op-amp macromodels, third-party copy. <https://xdevs.com/doc/Linear/AppNotes/AN48%20-%20Using%20the%20LTC%20Op%20Amp%20Macromodels.pdf>
46. Bot, 2013, RAMS, analysis of board failures (abstract only). <https://consensus.app/papers/details/w:d18dc308-2163-41e1-a513-3bfbc55166a2/?utm_source=claude_desktop>
47. onsemi, BC546 to BC548 data sheet. <https://www.onsemi.com/pdf/datasheet/bc546-d.pdf>
48. onsemi, BS170 and MMBF170 data sheet. <https://www.onsemi.com/pdf/datasheet/mmbf170-d.pdf>
49. NASA, EEE-INST-002, derating tables. <https://nepp.nasa.gov/docuploads/FFB52B88-36AE-4378-A05B2C084B5EE2CC/EEE-INST-002_add1.pdf>
50. ECSS, Q-ST-30-11C Rev.2, derating. <https://ecss.nl/wp-content/uploads/2022/07/ECSS-Q-ST-30-11C-Rev.2(23June2021).pdf>
51. System Reliability Center, worst-case circuit analysis. <https://s3vi.ndc.nasa.gov/ssri-kb/static/resources/wcca.pdf>
52. NASA, PD-ED-1212, worst-case analysis practice. <https://extapps.ksc.nasa.gov/Reliability/Documents/Preferred_Practices/1212.pdf>
53. Tselegkaridis, 2023, meta-analysis (abstract only). <https://consensus.app/papers/details/w:f39c9deb-4596-4789-af12-74603ceeef9f/?utm_source=claude_desktop>
54. Zacharia, 2014 (abstract only). <https://consensus.app/papers/details/w:044621da-2d7b-4fc2-9b9c-b346b2ea8126/?utm_source=claude_desktop>
55. Tokatlidis, 2024 (abstract only). <https://consensus.app/papers/details/w:adcc9c9a-c84e-4730-9c4f-c797fc45b4a6/?utm_source=claude_desktop>
56. KiCad source, ERC settings with the pin types. <https://gitlab.com/kicad/code/kicad/-/raw/master/eeschema/erc/erc_settings.cpp>
57. Texas Instruments, SLYT166, op-amp board layout. <https://www.ti.com/lit/pdf/slyt166>
58. Texas Instruments, SPRA953D, thermal metrics. <https://www.ti.com/lit/pdf/spra953>
59. KiCad source, list of DRC checks. <https://gitlab.com/kicad/code/kicad/-/raw/master/pcbnew/drc/drc_item.cpp>
60. Ucamco, Gerber format specification 2024.05. <https://www.ucamco.com/files/downloads/file_en/456/gerber-layer-format-specification-revision-2024-05_en.pdf>
61. KiCad source, trace width formulas (IPC-2221 and the IPC-2152 fit). <https://gitlab.com/kicad/code/kicad/-/raw/master/pcb_calculator/tracks_width_versus_current_formula.md>
62. Kinsel, 2024 (abstract only). <https://consensus.app/papers/details/w:36361109-23d5-46fc-9f23-b946eedd59bf/?utm_source=claude_desktop>
63. ROHM, SPICE model license. <https://micro.rohm.com/en/spice-models>
64. Wolfspeed, model license. <https://go.wolfspeed.com/diodeModel>
65. Texas Instruments, default software agreement, SSZO061. <https://www.ti.com/lit/SSZO061>
66. Analog Devices, SPICE model license, archived. <http://web.archive.org/web/20260207054335/https://www.analog.com/jp/license/spice-models.html>
67. GNU GPL version 3 (text read from a local copy). <https://www.gnu.org/licenses/gpl-3.0.html>
68. Microchip, MCP6001 macromodel, copy in a public repository. <https://git.c3pb.de/c3pb/heizung/-/commit/2cd8fd839a37f1cf54de48027533ae27cbf4b4ae.diff>
