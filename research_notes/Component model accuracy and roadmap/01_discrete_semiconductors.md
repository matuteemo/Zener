# Discrete semiconductors: real behavior versus the shipped models

Conventions. **G** = guaranteed limit in a data sheet table. **T** = typical table value. **Tc** = read by eye from a typical curve (about 5 to 10 % reading error). **SIM** = simulated for these notes with the local release worker (ngspice 45.2), never measured on a part. "Inference" is mine. All data sheet values are at 25 °C unless stated. Every linked document was opened unless it is listed under Gaps.

## Claim verdicts (C1 to C8, C12, C13, C19)

### Takeaway
The simulated numbers in the baseline reproduce. Three claims need correcting: C5 (the 5 ohm maximum is not true of the BS250P sold today), C8 (the effect is real, but 7 V is unsupported and the size depends heavily on it) and C6 (60 V is a guaranteed minimum; no data sheet opened gives an avalanche rating).

### Cited Findings

| Id | Verdict | Data sheet figure and condition | Correction or addition |
|---|---|---|---|
| C1 | **Confirmed**, and stronger than claimed | VF max 1 V at 10 mA (G) — [Vishay 1N4148](https://www.vishay.com/docs/81857/1n4148.pdf). About 0.735 V at 10 mA (Tc, Fig. 4) — [onsemi 1N914/4148](https://www.onsemi.com/pdf/datasheet/1n914-d.pdf) | SIM at 25 °C: 0.732 V. The model matches the typical curve, not only the limit |
| C2 | **Confirmed** | hFE at VCE 1 V: min 40/70/100/60/30 at 0.1/1/10/50/100 mA, max 300 at 10 mA (G) — [onsemi 2N3903/D](https://www.onsemi.com/pdf/datasheet/2n3903-d.pdf) | SIM: 201/198/175/115/81. Low-current loss is absent because the published ISE and NE terms were dropped (see the BJT section). How large the loss is depends on the maker |
| C3 | **Confirmed** | VCE(sat) max 0.2 V, VBE(sat) 0.65 to 0.85 V, both at 10 mA/1 mA (G) — [onsemi 2N3903/D](https://www.onsemi.com/pdf/datasheet/2n3903-d.pdf) | SIM: 0.087 V and 0.743 V |
| C4 | **Confirmed**; model is pessimistic against typical | 10 V/0.5 A: 1.2 T, 5 G max. 4.5 V/75 mA: 1.8 T, 5.3 G max — [onsemi NDS7002A/D rev 11](https://www.onsemi.com/pdf/datasheet/nds7002a-d.pdf). The 6.0 ohm maximum is in the other sheet, [onsemi 2N7000/D](https://www.onsemi.com/download/data-sheet/pdf/2n7000-d.pdf) | SIM 1.50 and 2.67 ohm: 25 % and 48 % above typical, inside both limits |
| C5 | **Partly right** | 10 V/0.2 A: 3.5 T, 5.0 max — [General Semiconductor BS250, 1999](https://hippo.feld.cvut.cz/katalog/pdf/BS250.PDF). But 9 T, 14 max — [Philips BS250, 1995](https://www.logosfoundation.org/instrum_gwr/roro/Datasheets/BS250.pdf); and 14 max, no typical — [Diodes BS250P, 2019](https://www.diodes.com/assets/Datasheets/BS250P.pdf) | The model (3.59 ohm) represents the 1999 part. The BS250P of the 2019 sheet may be up to 3.9 times worse, and is rated 45 V, not 60 V |
| C6 | **Confirmed for the model; the "real part" half is partly right** | V(BR)DSS min 60 V at 10 uA (G) — [onsemi](https://www.onsemi.com/pdf/datasheet/nds7002a-d.pdf); 70 V typical, 60 min — [Vishay 2N7000](https://www.vishay.com/docs/70226/70226.pdf) | Say "breaks down somewhere above 60 V, typically 70 V". Survival is **not verifiable**: see the MOSFET section |
| C7 | **Confirmed** | V(BR)CEO min 40 V at 1 mA, V(BR)CBO min 60 V at 10 uA (G) — [onsemi 2N3903/D](https://www.onsemi.com/pdf/datasheet/2n3903-d.pdf) | No typical is published. 40 V is the limit to warn at, not the voltage where a typical part breaks down |
| C8 | **Partly right** | V(BR)EBO min 6.0 V at 10 uA (G) — [onsemi 2N3903/D](https://www.onsemi.com/pdf/datasheet/2n3903-d.pdf) | Mechanism confirmed by two explanatory sources. 7 V is not a sourced typical value. See the astable section |
| C12 | **Confirmed**, with better numbers | See the LED table: 1.85 V T red, 3.3 V T InGaN green, blue and white, 5 V maximum reverse on all seven parts | 3.3 V with 100 ohm (SIM): 14.8 mA for the red WP7113SRD/D, 4.0 to 4.4 mA for InGaN, 11.3 mA shipped |
| C13 | **Confirmed** | VGS(th) 0.8 min, 2.1 T, 3.0 max at VDS = VGS, 1 mA — [onsemi](https://www.onsemi.com/pdf/datasheet/nds7002a-d.pdf) | SIM reproduces 191/180/13 mA. 180 to 191 mA is close to the 200 mA continuous rating, and 3.3 V drive is not specified |
| C19 | **Confirmed**; also applies to the NMOS output | BS250 Ciss 60 pF T (VDS 10 V) — [General Semiconductor](https://hippo.feld.cvut.cz/katalog/pdf/BS250.PDF). Philips BS250: Ciss 30/45, Coss 20/30, Crss 5/10 pF typ/max — [Philips](https://www.logosfoundation.org/instrum_gwr/roro/Datasheets/BS250.pdf) | Against Philips, 25 pF is only 17 % low; against General Semiconductor, 58 % low. Coss is missing in both cases |

### Inferences
- The claims compared mostly against maximum limits. Typical curves are the better reference for a model, and limits are the better reference for a warning.

### Gaps
- No typical V(BR)CEO or V(BR)EBO appears in any 2N3904 or 2N3906 sheet opened.

## 1N4148 diode

### Takeaway
This is the best model in the library: within a few millivolts to 20 mV of the typical curve from 0.1 to 100 mA. No urgent change is needed; only leakage and breakdown are off, and both on the harmless side.

### Cited Findings
- Limits (G): VF max 1 V at 10 mA; IR max 25 nA at 20 V, 5 uA at 75 V, 50 uA at 20 V and 150 °C; V(BR) min 100 V at 100 uA; CD max 4 pF; trr max 4 ns (10 mA, VR 6 V, RL 100 ohm) and 8 ns (IF = IR = 10 mA) — [Vishay 1N4148](https://www.vishay.com/docs/81857/1n4148.pdf)
- Ratings: VRRM 100 V, VR 75 V, IF 300 mA continuous, IF(AV) 150 mA, IFRM 500 mA, IFSM 2 A for 1 us, 440 mW at TL 45 °C or 500 mW at TL 25 °C, RthJA 350 K/W — [Vishay 1N4148](https://www.vishay.com/docs/81857/1n4148.pdf)
- onsemi rates the same part number at 200 mA average and 300 K/W, and says reverse current roughly doubles for every 10 °C — [onsemi 1N914/4148](https://www.onsemi.com/pdf/datasheet/1n914-d.pdf)
- onsemi publishes a `1n4148.lib`, but its content is the subcircuit of a different part number, **1N4148WT**, "calibrated for DC leakage, BV and capacitance". It uses separate sections for forward, leakage and breakdown (160 V at 25 °C from IBV·RBV) — [onsemi 1n4148.lib](https://www.onsemi.com/download/models/lib/1n4148.lib)

| Quantity | Real part | Shipped model (SIM or parameter) | Error | Fix |
|---|---|---|---|---|
| VF at 0.1 mA | 0.50 V (Tc) | 0.500 V | about 0 | none |
| VF at 1 mA | 0.62 V (Tc) | 0.613 V | -7 mV | none |
| VF at 10 mA | 0.735 V (Tc); 1.0 V max | 0.732 V | -3 mV | none |
| VF at 100 mA | 0.92 V (Tc) | 0.903 V | -17 mV | none |
| VF at 1 mA versus temperature | about 0.73 V at -40 °C, 0.62 V at 25 °C, 0.575 V at 65 °C (Tc, Fig. 6) | 0.736/0.613/0.535 V | up to -40 mV at 65 °C | EG/XTI fit, only when temperature is exposed |
| Leakage at 20 V | 18 nA (Tc); 25 nA max | 4.4 nA | 4 times low | ISR/NR or a parallel resistor; low priority |
| Breakdown | 140 V at 10 uA (Tc); 100 V min at 100 uA | BV=110 at 1 uA | 30 V low but legal | keep: conservative |
| Capacitance at 0 V | 4 pF max | CJO 0.70 pF | below limit; typical not published | optional |
| Reverse recovery | 4 ns max | TT 3.48 ns | not simulated | none |

Curve readings are from [onsemi 1N914/4148](https://www.onsemi.com/pdf/datasheet/1n914-d.pdf), Figs. 1 to 6.

### Inferences
- The diode needs ratings (75 V, 300 mA, 500 mW) for warnings more than it needs new parameters.

### Gaps
- The Nexperia 1N4148 sheet returned HTTP 403 and was not read.

## 2N3904 and 2N3906

### Takeaway
The shipped BJT models are Fairchild's published models with the low-current term removed and BF lowered to compensate. Restoring that term fixes the gain curve for the NPN. **Manufacturer models do not contain breakdown either**, so breakdown and ratings must be added by us in any case.

### Cited Findings
Published models compared with ours. Fairchild model text: [2N3904](https://people.ece.cornell.edu/land/courses/ece4760/FinalProjects/s2007/aw259_bkr24/2N3904.pdf), [2N3906](https://people.ece.cornell.edu/land/courses/ece4760/FinalProjects/s2007/aw259_bkr24/2N3906.pdf). onsemi libraries: [2n3904.lib](https://www.onsemi.com/download/models/lib/2n3904.lib), [2n3906.lib](https://www.onsemi.com/download/models/lib/2n3906.lib), [mmbt3904lt1.lib](https://www.onsemi.com/download/models/lib/mmbt3904lt1.lib).

| Parameter | NPN ours | NPN Fairchild | NPN onsemi lib | PNP ours | PNP Fairchild | PNP onsemi lib |
|---|---|---|---|---|---|---|
| IS | 6.734f | 6.734f | 1.265e-10 | 1.41f | 1.41f | 7.755e-12 |
| NF | default 1 | default 1 | 1.5 | default 1 | default 1 | 1.355 |
| BF | **200** | **416.4** | 206.3 | 180 | 180.7 | 194.1 |
| ISE / NE | **missing** | 6.734 (see note) / 1.259 | 2.308e-9 / 3.311 | missing | 0 / 1.5 | 1.885e-12 / 1.817 |
| VAF | 74.03 | 74.03 | 1000 | 18.7 | 18.7 | 156.4 |
| IKF | 66.78 mA | 66.78 mA | 27.2 mA | 80 mA | 80 mA | 66.0 mA |
| RB / RC | 10 / 1 | 10 / 1 | 5.84 / 2.66 | 10 / 2.5 | 10 / 2.5 | 6.49 / 2.45 |
| XTB (gain versus temperature) | **missing (0)** | 1.5 | 0.1 | **missing (0)** | 1.5 | 0.1 |
| ITF / VTF / XTF | missing | 0.4 / 4 / 2 | 0.0106 / 8.75 / 0.91 | missing | 0.4 / 4 / 6 | 0.0106 / 9.10 / 0.93 |
| VJE, VJC, FC | default | 0.75, 0.75, 0.5 (equal to defaults) | 0.4, 0.4, 0.512 | default | 0.75, 0.75, 0.5 | 0.4, 0.4, 0.479 |
| Any breakdown | none | none | none | none | none | none |

Note: the Fairchild sheet prints `Ise=6.734` with no unit suffix, in both copies opened ([Cornell](https://people.ece.cornell.edu/land/courses/ece4760/FinalProjects/s2007/aw259_bkr24/2N3904.pdf), [Washington](https://staff.washington.edu/kd1uj/BEE332/Lab1/NationalInstruments2N3904Datasheet.pdf)). 6.734 A is impossible; I read it as 6.734f (inference: same digits as IS, and it reproduces a realistic gain curve).

Gain at VCE 1 V. The data sheet minimum is G; everything else is SIM unless marked.

| IC | 0.01 mA | 0.1 mA | 1 mA | 10 mA | 50 mA | 100 mA |
|---|---|---|---|---|---|---|
| 2N3904 minimum (G) | - | 40 | 70 | 100 (max 300) | 60 | 30 |
| 2N3904 onsemi curve, relative to 10 mA (Tc, Fig. 15) | - | 0.45 | 0.78 | 1.0 | 0.5 | about 0.3 |
| NPN shipped | 201 | 201 | 198 | 175 | 115 | 81 |
| NPN Fairchild full (ISE = 6.734f) | 65 | 96 | 133 | 160 | 130 | 100 |
| NPN onsemi lib | 22 | 61 | 116 | 119 | 61 | 37 |
| 2N3906 minimum (G) | - | 60 | 80 | 100 (max 300) | 60 | 30 |
| 2N3906 Fairchild/onsemi curve (Tc, Fig. 1) | - | about 110 | about 125 | about 138 | about 115 | about 75 |
| PNP shipped | 184 | 183 | 181 | 162 | 112 | 80 |
| PNP onsemi lib | 78 | 102 | 122 | 119 | 79 | 55 |

- Sources for the rows above: [onsemi 2N3903/D](https://www.onsemi.com/pdf/datasheet/2n3903-d.pdf), [onsemi/Fairchild PZT3906](https://www.onsemi.com/pdf/datasheet/pzt3906-d.pdf).
- **Conflict between makers.** Fairchild's 2N3904 curve at VCE 5 V is almost flat, about 230 from 0.1 to 10 mA (Tc, Fig. 1) — [Fairchild/onsemi PZT3904](https://www.onsemi.com/download/data-sheet/pdf/pzt3904-d.pdf). onsemi's own curve falls to 0.45 at 0.1 mA — [onsemi 2N3903/D](https://www.onsemi.com/pdf/datasheet/2n3903-d.pdf). So the shipped flat gain resembles one maker's typical part, and not the other's.
- Gain versus temperature: on the onsemi curve at 1 mA, about 0.42 at -55 °C, 0.78 at 25 °C and 1.15 at 125 °C relative to the 25 °C peak (Tc) — [onsemi 2N3903/D](https://www.onsemi.com/pdf/datasheet/2n3903-d.pdf). SIM at 1 mA: shipped model 198 at both extremes; with XTB=1.5, 82 at -55 °C and 204 at 125 °C.
- VBE temperature coefficient: about -1.5 to -2 mV/°C at low current, tending to -1 mV/°C at high current (Tc, Fig. 18) — [onsemi 2N3903/D](https://www.onsemi.com/pdf/datasheet/2n3903-d.pdf)
- Ratings, both types in TO-92: VCEO 40 V, IC 200 mA, 625 mW at TA 25 °C, derate 5 mW/°C, RthJA 200 °C/W, RthJC 83.3 °C/W, TJ max 150 °C. VEBO is **6 V for the NPN and 5 V for the PNP**. VCBO is 60 V and 40 V — [PZT3904](https://www.onsemi.com/download/data-sheet/pdf/pzt3904-d.pdf), [PZT3906](https://www.onsemi.com/pdf/datasheet/pzt3906-d.pdf)
- 2N3906 saturation limits: VCE(sat) max 0.25 V and VBE(sat) 0.65 to 0.85 V at 10 mA/1 mA (G) — [PZT3906](https://www.onsemi.com/pdf/datasheet/pzt3906-d.pdf). SIM shipped: 0.061 V and 0.791 V.
- The ngspice BJT has no breakdown parameter. It has limits that only produce warnings: `vbe_max`, `vbc_max`, `vce_max`, `ic_max`, `ib_max`, `pd_max`, `te_max` — [ngspice source, bjt.c](https://raw.githubusercontent.com/deepin-community/ngspice/master/src/spicelib/devices/bjt/bjt.c)

| Behavior | Real | Model | Error | Fix |
|---|---|---|---|---|
| NPN low-current gain | falls to 0.45 of peak at 0.1 mA (onsemi) or stays flat (Fairchild) | flat | up to about 2 times too high at 0.1 mA | BF=416.4 ISE=6.734e-15 NE=1.259 NC=2 (Fairchild) |
| PNP gain | about 110 to 138 from 0.1 to 10 mA | 183 to 162 | +17 to +66 % | onsemi 2n3906.lib set, or add ISE/NE and lower BF |
| Gain versus temperature | about 2.7 times from -55 to 125 °C | none | full effect missing | XTB=1.5 (Fairchild) |
| Emitter-base breakdown | min 6 V (NPN), 5 V (PNP) | none | unlimited reverse voltage | external diode, base to emitter; see the next section |
| Collector-emitter breakdown | min 40 V | blocks any voltage (SIM: 0.12 nA at 60 V) | unlimited | `vce_max=40` warning first; optional collector-emitter breakdown diode |
| Power | 625 mW, 200 °C/W | not computed | - | warning from VCE·IC + VBE·IB |

### Inferences
- With the Fairchild set, simulated gain passes every guaranteed minimum and the 10 mA maximum, and its shape (0.60/0.83/1.0 at 0.1/1/10 mA) lies between the two makers' curves. This is the smallest well-sourced correction for the NPN.
- The library parameter `current_gain` is BF. After adding ISE, BF no longer equals the gain the user sees, so the parameter would need a new meaning or name.
- The onsemi library files state "commercial use or resale restricted" and "proprietary". Copying them into a GPLv3 repository is a licensing question for the developer. The data sheet values are a safer basis.

### Gaps
- No safe-operating-area graph exists in the 2N3904 and 2N3906 sheets opened, so power and current limits are the only sourced boundary.
- The onsemi `2n3906-d.pdf` returned HTTP 504; the PZT3906 sheet, which covers the 2N3906, was used instead.

## Does base-emitter breakdown change the astable frequency?

### Takeaway
Yes, when the supply exceeds the actual breakdown voltage by about 1 V or more. Two sources explain it and none that I opened measures it. For typical parts the sources place the onset nearer 9 to 10 V than 6 V.

### Cited Findings
- The off transistor's base-emitter junction is reverse biased "by an amount almost equal to the supply voltage and will zener (and upset the timing action)" if that exceeds the breakdown voltage, "typically about 10 V". Frequency is almost independent of supply from 1.5 to 9 V. The fix is a silicon diode in series with each base — [Nuts & Volts, Bipolar Transistor Cookbook part 6](https://nutsvolts.com/magazine/article/bipolar_transistor_cookbook_part_6)
- Diodes in series with base or emitter are required when the supply exceeds the breakdown voltage, "typically around 5-10 volts for general purpose silicon transistors" — [Wikipedia, Multivibrator](https://en.wikipedia.org/wiki/Multivibrator)
- A patent on multi-stage astables states that this reverse voltage "causes the degradation and breakdown of the transistor" and adds emitter diodes to prevent it — [US4025877A](https://patents.google.com/patent/US4025877A/en)

SIM, C8 circuit (47k and 47.5k, 1 uF), frequency in Hz against assumed breakdown voltage:

| Supply | none | 6 V (guaranteed minimum) | 7 V | 8.7 V | 10 V |
|---|---|---|---|---|---|
| 5 V | 14.6 | 14.6 | 14.6 | 14.6 | 14.6 |
| 7 V | 14.8 | 15.0 | 14.8 | 14.8 | 14.8 |
| 9 V | 14.9 | 18.3 | 16.5 | 14.9 | 14.9 |
| 12 V | 15.0 | 23.2 | 20.7 | 17.8 | 16.1 |
| 15 V | 15.1 | 28.0 | 25.0 | 21.2 | 19.2 |

### Inferences
- The closed form explains it: each half period is R·C·ln((VCC + Vr)/(VCC - VBE)), where Vr is the smaller of (VCC - VBE) and the breakdown voltage. It agrees with the simulation to within about 7 %.
- At 9 V a real 2N3904 may show no change at all, or up to +23 % for a part at the guaranteed minimum. C8 should be stated as a range, not as one number.
- Suggested addition: a diode from base to emitter with a negligible forward current, for example `D(IS=1e-20 BV=... IBV=1e-5)`, anode at the base and cathode at the emitter (swapped for the PNP). BV=6 (NPN) and BV=5 (PNP) are sourced and pessimistic. A typical value near 8 to 9 V is plausible but not sourced here.
- A warning at VEBO is as important as the breakdown itself, because the shipped circuit would teach a design that overstresses the part.

### Gaps
- An element14 blog reports 8.7 V measured on one 2N3904. The page did not answer, so this comes only from a search summary and **must not be cited as evidence**. The 8.7 V column above is illustrative.
- Two forum threads and an astable PDF on mikrocontroller.net returned HTTP 403. A paper on gain loss after emitter-base stress (Joshi, 1987) could not be opened. Gain loss from repeated breakdown is therefore supported here only by the patent's word "degradation".

## 2N7000 and BS250

### Takeaway
Shipped DC behavior is acceptable at low current for both parts. What is missing is breakdown, output capacitance, subthreshold conduction and high-current compression. ngspice's built-in VDMOS model provides all of these with one `.model` line, and a trial fit works in the project's own worker.

### Cited Findings

2N7000, from [onsemi NDS7002A/D](https://www.onsemi.com/pdf/datasheet/nds7002a-d.pdf) unless noted:

| Quantity | Min | Typ | Max | Condition |
|---|---|---|---|---|
| VGS(th) | 0.8 V | 2.1 V | 3.0 V | VDS = VGS, 1 mA |
| RDS(on) | - | 1.2 ohm | 5 ohm | 10 V, 500 mA |
| RDS(on) at 125 °C | - | 1.9 ohm | 9 ohm | 10 V, 500 mA |
| RDS(on) | - | 1.8 ohm | 5.3 ohm | 4.5 V, 75 mA |
| gFS | 100 mS | 320 mS | - | 10 V, 200 mA |
| Ciss / Coss / Crss | - | 20 / 11 / 4 pF | 50 / 25 / 5 pF | VDS 25 V, VGS 0, 1 MHz |
| V(BR)DSS | 60 V | 70 V ([Vishay](https://www.vishay.com/docs/70226/70226.pdf)) | - | 10 uA |
| IDSS | - | - | 1 uA | VDS 48 V, VGS 0 |
| Body diode VSD | - | 0.85 V ([Microchip](https://ww1.microchip.com/downloads/en/DeviceDoc/2N7000-N-Channel-Enhancement-Mode-Vertical-DMOS-FET-Data-Sheet-20005695A.pdf)) | - | 200 mA |

- Ratings: 60 V, VGS ±20 V, 200 mA continuous, 500 mA pulsed, 400 mW, 312.5 °C/W — [onsemi](https://www.onsemi.com/pdf/datasheet/nds7002a-d.pdf). A safe-operating-area graph exists there (Fig. 13).
- **3.3 V drive is not specified.** The lowest gate voltage with an RDS(on) limit is 4.5 V in the [onsemi](https://www.onsemi.com/pdf/datasheet/nds7002a-d.pdf) and [Microchip](https://ww1.microchip.com/downloads/en/DeviceDoc/2N7000-N-Channel-Enhancement-Mode-Vertical-DMOS-FET-Data-Sheet-20005695A.pdf) sheets. A part at the 3.0 V threshold limit is only guaranteed 1 mA at 3.0 V.
- **Avalanche.** The word "avalanche" and any unclamped-inductive or EAS rating are absent from all seven MOSFET sheets searched ([onsemi](https://www.onsemi.com/pdf/datasheet/nds7002a-d.pdf), [Vishay](https://www.vishay.com/docs/70226/70226.pdf), [Microchip](https://ww1.microchip.com/downloads/en/DeviceDoc/2N7000-N-Channel-Enhancement-Mode-Vertical-DMOS-FET-Data-Sheet-20005695A.pdf), [BS250P](https://www.diodes.com/assets/Datasheets/BS250P.pdf), [BS250KL](https://www.vishay.com/docs/72712/72712.pdf), [BS250 1999](https://hippo.feld.cvut.cz/katalog/pdf/BS250.PDF), [ZVP2106A](https://www.diodes.com/assets/Datasheets/ZVP2106A.pdf)). onsemi only says "rugged".

P-channel parts sold or documented as BS250 differ widely:

| Part | VDS | VGS(th) | RDS(on) at 10 V | RDS(on) at 4.5 V | ID | Capacitance |
|---|---|---|---|---|---|---|
| [BS250P, Diodes 2019](https://www.diodes.com/assets/Datasheets/BS250P.pdf) | 45 V | 1 to 3.5 V | 14 ohm max, 200 mA | not specified | 230 mA | Ciss 60 pF T |
| [BS250, Philips 1995](https://www.logosfoundation.org/instrum_gwr/roro/Datasheets/BS250.pdf) | 45 V | 1 to 3.5 V | 9 T, 14 max, 200 mA | not specified | 250 mA | 30/20/5 pF T |
| [BS250, General Semiconductor 1999](https://hippo.feld.cvut.cz/katalog/pdf/BS250.PDF) | 60 V min, 70 T | 1/2/3 V | 3.5 T, 5 max, 200 mA | not specified | 250 mA | Ciss 60 pF T |
| [BS250KL, Vishay 2004](https://www.vishay.com/docs/72712/72712.pdf) | 60 V | 1/2.1/3 V at 250 uA | 3.1 T, 6 max, 500 mA | 5.5 T, 10 max, 25 mA | 270 mA | Qg 1.7 nC T |

- What vendors use: Fairchild's 2N7002 model (not 2N7000) is a subcircuit with a LEVEL=3 channel (VTO 2.10, KP 1.022, THETA 0.04, VMAX 5e5), RG 1.58 ohm, a 60 V breakdown diode, a separate body diode (IS 3e-14, RS 2.0, TT 52 ns), a switched non-linear gate-drain capacitance (46 pF maximum), temperature terms and a thermal network — [onsemi 2n7002.lib](https://www.onsemi.com/download/models/lib/2n7002.lib)
- ngspice VDMOS is "based on the MOS1 model"; "the Meyer capacitance has been replaced by a special cap model"; the body diode "defines the reverse behavior, but also the breakdown of the transistor"; subthreshold (`ksubthres`) and quasi-saturation are available — [ngspice README.vdmos](https://raw.githubusercontent.com/deepin-community/ngspice/master/README.vdmos)
- VDMOS also accepts `vds_max`, `vgs_max`, `id_max`, `pd_max`, `te_max`, `derating` and self-heating (`rthjc`, `rthca`) — [ngspice source, vdmos.c](https://raw.githubusercontent.com/deepin-community/ngspice/master/src/spicelib/devices/vdmos/vdmos.c). The MOS1 parameter list has no breakdown, subthreshold or maximum-rating parameter — [mos1.c](https://raw.githubusercontent.com/deepin-community/ngspice/master/src/spicelib/devices/mos1/mos1.c)
- VDMOS parameters can be extracted from data sheet plots, with ksubthres = 0.1 as the recommended starting value — [VDMOS extraction guide](https://kolegite.com/EE_library/application_notes/power_devices/VDMOS_extraction.pdf)

2N7000, shipped model against the typical part and a trial VDMOS fit (SIM). Real currents are Tc from onsemi Fig. 1 at VDS 5 V:

| Quantity | Real | Shipped LEVEL=1 | Error | Trial VDMOS |
|---|---|---|---|---|
| ID at VGS 3 V | about 80 mA | 109 mA | +36 % | 101 mA |
| ID at VGS 4 V | about 400 mA | 483 mA | +21 % | 375 mA |
| ID at VGS 5 V | about 820 mA | 1118 mA | +36 % | 755 mA |
| ID at VGS 6 V | about 1270 mA | 1918 mA | +51 % | 1209 mA |
| RDS(on) 10 V / 4.5 V | 1.2 / 1.8 ohm T | 1.50 / 2.67 | +25 / +48 % | 1.18 / 1.68 |
| VGS at 1 mA | 2.1 V T | 2.19 V | +4 % | 2.12 V |
| Ciss | 20 pF T | 25 pF | +25 % | 20.7 pF |
| Coss | 11 pF T | 5 pF | -55 % | 11.0 pF |
| Crss | 4 pF T, strongly voltage dependent (20 pF at 1 V, Tc) | 5 pF constant | shape missing | non-linear |
| 100 mH coil peak at 12 V | breaks down above 60 V, 70 V T | 16.6 kV | no limit | 70.3 V |
| Current below threshold | exists; no curve published | 0 | - | modeled |

Trial model (my fit, not a vendor model):

`M<ref> d g s MX` with `.model MX VDMOS(NCHAN VTO=2.1 KP=0.3 RD=0.05 RS=0.9 RG=20 LAMBDA=0.005 MTRIODE=2 KSUBTHRES=0.1 BV=70 IBV=1e-5 CGS=17p CGDMAX=50p CGDMIN=2.5p A=0.6 CJO=35p VJ=0.5 M=0.4 IS=1e-14 RB=0.2 TT=50n)`

PMOS, SIM against the General Semiconductor curve at VDS 10 V (Tc):

| -VGS | 4 V | 5 V | 6 V | 7 V |
|---|---|---|---|---|
| Real | about 100 mA | about 270 mA | about 470 mA | about 720 mA |
| Shipped | 123 mA | 276 mA | 490 mA | 763 mA |

- A P-channel VDMOS with the same VTO, KP and RD gave identical DC results (SIM), so the change can be made without altering current behavior.

### Inferences
- LEVEL=1 is fine for a switch well inside its ratings. It fails for inductive loads, switching edges, micropower (sub-threshold) circuits and currents near or above the pulsed rating.
- RG=20 ohm, KSUBTHRES=0.1, TT=50 ns and the P-channel capacitances are placeholders, not data sheet values.
- Breakdown in the model must come with a warning. Otherwise a coil without a diode "works" at 70 V and the user builds it. Stored energy in the C6 case is about 0.7 mJ (0.5 · 0.1 H · (0.12 A)²), and no source says a 2N7000 survives it.
- "BS250" is not one part. A named model should follow a part that can be bought; for the BS250P that means 45 V and up to 14 ohm.

### Gaps
- No sheet opened gives a subthreshold curve or slope.
- The Diodes BS250P SPICE model and the Zetex application note were not obtainable (HTTP 404 and 403).
- The ngspice manual site returned HTTP 403. Statements about ngspice come from a source mirror; the worker links ngspice 45.2, whose library contains the same limit messages, and VDMOS with BV was confirmed by running it.
- In one test with `.options warn=1` and `id_max` exceeded, no limit message reached the worker's output. Whether the setting was accepted or the message is discarded was not determined.

## LEDs

### Takeaway
One LED model cannot represent the colors: the typical range is 1.85 to 3.3 V. The shipped 2.22 V at 20 mA is close only to a yellow-green GaP part. Every part opened is limited to 5 V in reverse.

### Cited Findings
All parts are Kingbright 5 mm (T-1 3/4). VF tolerance is ±0.1 V.

| Part | Color, material | VF typ | VF max | At | IF max DC | VR max | VF temperature coefficient |
|---|---|---|---|---|---|---|---|
| [WP7113SRD/D](https://www.kingbrightusa.com/images/catalog/SPEC/WP7113SRD-D.pdf) | super bright red | 1.85 V | 2.5 V | 20 mA | 30 mA | 5 V | -1.9 mV/°C |
| [WP7113ID](https://www.kingbrightusa.com/images/catalog/SPEC/WP7113ID.pdf) | high efficiency red, GaAsP/GaP | 1.9 V | 2.3 V | 10 mA | 30 mA | 5 V | -1.9 mV/°C |
| [WP7113YD](https://www.kingbrightusa.com/images/catalog/SPEC/WP7113YD.pdf) | yellow, GaAsP/GaP | 1.95 V | 2.4 V | 10 mA | 30 mA | 5 V | -2.0 mV/°C |
| [WP7113GD](https://www.kingbrightusa.com/images/catalog/SPEC/WP7113GD.pdf) | green, GaP | 2.0 V | 2.4 V | 10 mA | 25 mA | 5 V | -1.8 mV/°C |
| [WP7113ZGC](https://www.kingbrightusa.com/images/catalog/SPEC/WP7113ZGC.pdf) | green, InGaN | 3.3 V | 4.1 V | 20 mA | 25 mA | 5 V | not read |
| [WP7113QBC/D](https://www.kingbrightusa.com/images/catalog/SPEC/WP7113QBC-D.pdf) | blue, InGaN | 3.3 V | 4.0 V | 20 mA | 30 mA | 5 V | -3.0 mV/°C |
| [WP7113QWC/D](https://www.kingbrightusa.com/images/catalog/SPEC/WP7113QWC-D.pdf) | white, InGaN | 3.3 V | 4.0 V | 20 mA | 30 mA | 5 V | -3.0 mV/°C |

- Reverse current at 5 V: 10 uA max for the red, yellow and GaP green parts, 50 uA max for InGaN (same sheets). No sheet gives a reverse breakdown voltage; 5 V is a rating.
- Dynamic resistance (Tc, slope of the IF-VF graph between about 10 and 30 mA, or 10 and 20 mA for GaP): about 5 ohm for [WP7113SRD/D](https://www.kingbrightusa.com/images/catalog/SPEC/WP7113SRD-D.pdf), about 20 ohm for [WP7113GD](https://www.kingbrightusa.com/images/catalog/SPEC/WP7113GD.pdf), about 20 to 25 ohm for [WP7113QBC/D](https://www.kingbrightusa.com/images/catalog/SPEC/WP7113QBC-D.pdf).

Candidate parameters (my fits through the typical VF point; N and RS chosen to approximate the graph slope; SIM):

| LED | IS | N | RS | VF at 10 / 20 mA | 3.3 V, 100 ohm | 5 V, 220 ohm |
|---|---|---|---|---|---|---|
| Shipped | 1e-20 | 2 | 2 | 2.16 / 2.22 V | 11.3 mA | 12.8 mA |
| Red WP7113SRD/D | 1.88e-17 | 2 | 3 | 1.78 / 1.85 V | 14.8 mA | 14.5 mA |
| Red WP7113ID | 7.73e-18 | 2 | 10 | 1.90 / 2.04 V | 13.5 mA | 13.8 mA |
| Yellow WP7113YD | 2.94e-18 | 2 | 10 | 1.95 / 2.09 V | 13.1 mA | 13.6 mA |
| Green GaP WP7113GD | 1.12e-18 | 2 | 10 | 2.00 / 2.14 V | 12.6 mA | 13.4 mA |
| Green InGaN, white | 5.10e-15 | 4 | 15 | 3.08 / 3.30 V | 4.0 mA | 8.9 mA |
| Blue | 9.12e-15 | 4 | 18 | 3.05 / 3.30 V | 4.4 mA | 9.0 mA |

### Inferences
- At 5 V with a series resistor, the shipped model's error is about -5 to -12 % for non-InGaN colors and about +43 % for InGaN. At 3.3 V it is about -24 % to -10 % and about +160 to +180 %. The color choice matters most at low supply voltage.
- A blue or white LED at its 4.0 V maximum would barely conduct from 3.3 V.
- Reverse: warn above 5 V. Do not invent a BV.

### Gaps
- Vishay TLH-series LED sheets returned 404, so all LED data come from one maker. The sheets do not give dynamic resistance as a number.

## Recommended order of corrections

### Takeaway
Ratings with warnings and per-part identity matter more for real PCBs than extra curve accuracy, because most DC errors here are smaller than the part-to-part spread.

### Cited Findings
- Spread within one part number: threshold 0.8 to 3.0 V and RDS(on) 1.2 typical to 5 ohm maximum — [onsemi 2N7000](https://www.onsemi.com/pdf/datasheet/nds7002a-d.pdf); gain 100 to 300 at 10 mA — [onsemi 2N3904](https://www.onsemi.com/pdf/datasheet/2n3903-d.pdf)

### Inferences
1. LED color variants (largest everyday error, one line each).
2. MOSFETs to VDMOS with BV and capacitances.
3. BJT emitter-base breakdown, 6 V NPN and 5 V PNP.
4. Rating warnings: VCEO, VEBO, VDS, VGS, ID, IC, power, LED reverse voltage and current.
5. NPN ISE/NE and BF from Fairchild; PNP gain is 17 to 66 % too high below 10 mA; XTB with any temperature feature.
6. Worst-case mode using minimum and maximum VGS(th) and hFE, since a typical-only simulation cannot show that a 3.3 V gate drive may fail.
7. Decide which real part "BS250" means before tuning it.

### Gaps
- Nothing here was measured on a physical component. The trial models should be tested against the tables above before adoption.
