# Passives, switches, sources and instruments: real behavior versus the shipped models

How to read this file:
- "Max", "min" and "guaranteed" are data sheet limits. "Typical" is what the manufacturer calls typical, or an example. "Calculated" is my arithmetic on sourced numbers.
- Model quotes come from `assets/library/<id>.json`, read on 2026-12-24.
- Every cited document was opened and its text read, except where Gaps says otherwise. None of the proposed circuits was simulated.

## 1. Verdicts on C15 and C16

### Takeaway
C15 is **confirmed** for passives, sources, switches and instruments. C16 is **confirmed as a description of the models**. Two refinements matter for design: the fixed capacitor leakage and missing ESR are harmless for a small ceramic or film part but wrong for an electrolytic, and the largest class 2 ceramic error (DC bias) is not in C16 at all.

### Cited Findings

| Claim | Verdict | Evidence |
|---|---|---|
| C15: no component computes power or warns about maximum ratings | **Confirmed** (code reading) | None of the 11 descriptors has a rating parameter. A case-insensitive search of `modules`, `openspec/specs`, `specs/schemas`, `assets/library`, `apps` and `tools` for `max_power`, `power_rating`, `rated_`, `absolute maximum`, `overload` and `dissipat` returned only four unrelated hits (`GENERATED_DIR` in a CMake file). Real parts have firm limits: 0.125 W for an 0603 and 0.4 W for a 0207 leaded resistor (section 2) |
| C16a: capacitor has leakage but no ESR | **Confirmed** | `C{ref}` in parallel with `R{ref}_leakage` = 1e8 ohm; no series resistance or inductance |
| C16b: inductor has series resistance, no saturation, no parallel capacitance | **Confirmed** | `L{ref}` in series with `R{ref}_series` = 1 ohm |
| C16c: no temperature or tolerance anywhere | **Confirmed** for these 11 files | No such parameter; resistor is `R{ref} ... {param.resistance}` |
| Implied by C16: these omissions make the models wrong | **Partly right** | Depends on the part; see the priority table below |

### Inferences
Priority for a circuit that will be built, most design-changing first (my judgment):

| Priority | Omission | Why it changes a real design |
|---|---|---|
| 1 | No power or rating check (C15) | A 100 ohm resistor on 5 V dissipates 0.25 W, twice the 0.125 W rating of a CRCW0603. The simulation looks normal |
| 2 | Sources: 0.1 ohm and no current limit | Shorting the 5 V default source gives 50 A. A fresh CR2032 has about 10 ohm |
| 3 | Electrolytic ESR | Ripple and switching losses are understated: up to 0.4 ohm for 100 uF 25 V in one low-impedance series |
| 4 | Class 2 ceramic DC bias | 4.7 uF can become 1.5 uF |
| 5 | Meter burden on mA and uA ranges | Model 0.01 ohm; a real meter has 1.8 ohm or 100 ohm |
| 6 | Generator 50 ohm output | Half the amplitude into a 50 ohm load |
| 7 | Contact bounce | Matters for counters and interrupts, not for an LED |
| 8 | Inductor DCR default and saturation | 1 ohm is optimistic for small 1 mH parts |
| 9 | Probe capacitance | Matters with high-impedance nodes or fast edges |
| 10 | Resistor temperature coefficient, resistor and capacitor inductance | Negligible for general Phase 1 circuits |

### Gaps
- C15 rests on reading the descriptors and on a keyword search, not on a full code review.

## 2. Resistors

### Takeaway
The ideal resistor is electrically adequate. What is missing is a power and voltage check, and a way to see the effect of tolerance.

### Cited Findings
- Leaded SFR25 (0207 size): tolerance ±5 % or ±1 %, temperature coefficient ±250 or ±100 ppm/K, 0.4 W at 70 °C ambient (0.5 W for SFR25H), maximum operating voltage 250 V (350 V for SFR25H), thermal resistance 200 K/W, permissible film temperature 155 °C — [Vishay SFR25 data sheet](https://www.vishay.com/docs/28722/sfr25.pdf)
- The same sheet allows full power up to 70 °C, with a derating curve above that and a 155 °C film limit — [Vishay SFR25 data sheet](https://www.vishay.com/docs/28722/sfr25.pdf)
- Chip resistors (CRCW e3): ±5 % or ±1 %, ±200 or ±100 ppm/K, 155 °C film limit. Rated dissipation at 70 °C and maximum voltage — [Vishay CRCW data sheet](https://www.vishay.com/docs/20035/dcrcwe3.pdf):

| Size | Power, extended mode | Power, standard mode | Max voltage |
|---|---|---|---|
| 0402 | 0.10 W | 0.063 W | 75 V (50 V standard) |
| 0603 | 0.125 W | 0.10 W | 75 V |
| 0805 | 0.25 W | 0.125 W | 150 V |
| 1206 | 0.25 W | not extracted | 200 V |
| 2512 | 1.0 W | not extracted | 500 V |

### Inferences
- The limit is the smaller of `sqrt(P*R)` and the maximum voltage. A 0.4 W, 250 V part becomes voltage-limited above about 156 kohm (250² / 0.4).
- 100 ppm/K over 50 K is 0.5 %, ten times less than a 5 % tolerance. Tolerance deserves priority over temperature.
- Two 5 % resistors in an equal divider give 47.5 % to 52.5 % of the input in the worst case.

| Real behavior | Model | Changes a design? | Simplest standard cover |
|---|---|---|---|
| 0.1 to 1 W by size, 75 to 500 V | `resistance: 1000`, no rating | **Yes**: overheating is invisible | Keep `R`. Add `power_rating` and optionally `max_voltage` as metadata, compare with V·I after simulation. No SPICE change |
| ±1 % or ±5 % | none | Yes for dividers, references, timing | `tolerance` parameter with worst-case or Monte Carlo runs (later phase) |
| ±100 to ±250 ppm/K | none | Rarely | Linear `R(T)` coefficient (later phase) |

### Gaps
- IEC 60062 and IEC 60115 were not opened. The tolerance classes above are those these two series offer, not the full standard list.

## 3. Capacitors

### Takeaway
100 Mohm and no ESR is **reasonable for a 1 uF ceramic or film capacitor at room temperature** and **not reasonable for a 100 uF electrolytic**. There the guaranteed leakage is about 100 times larger and ESR can reach tenths of an ohm at 100 kHz and about 2 ohm at 120 Hz.

### Cited Findings

**Aluminum electrolytic**
- General-purpose UVR series: ±20 % at 120 Hz; leakage max 0.01·C·V (uA, with C in uF) after 2 minutes and 0.03·C·V after 1 minute at 20 °C for 6.3 to 100 V parts; loss tangent at 120 Hz max 0.28 at 6.3 V, 0.16 at 25 V, 0.12 at 50 V — [Nichicon UVR data sheet](https://www.nichicon.co.jp/english/series_items/catalog_pdf/e-uvr.pdf)
- Low-impedance YXF series: leakage max 0.01·C·V or 3 uA, whichever is greater. Maximum impedance at 100 kHz and 20 °C: 100 uF 25 V 0.40 ohm (1.6 ohm at -10 °C); 100 uF 6.3 V 0.90 ohm; 1000 uF 25 V 0.062 ohm; 1 uF 50 V 4.0 ohm. The sheet marks this series obsolete, so use it as a magnitude — [Rubycon YXF data sheet](https://www.rubycon.co.jp/wp-content/uploads/catalog-aluminum/YXF.pdf)
- Leakage rises with temperature and falls with lower applied voltage and with time — [Nippon Chemi-Con technical note](https://mouser.com/pdfdocs/ucc_electrolyticcapacitortechnicalnotes.pdf)
- The manufacturer's equivalent circuit is C, ESR and ESL in series. ESR varies with frequency and temperature; ESL can be taken as constant — [Rubycon technical notes](https://www.mouser.com/pdfDocs/al-technical-note_en.pdf)
- Reverse polarity: as little as 1 V can reduce capacitance; 2 to 3 V can shorten life; higher values can open the vent or cause destructive failure — [Nippon Chemi-Con technical note](https://mouser.com/pdfdocs/ucc_electrolyticcapacitortechnicalnotes.pdf)

**Ceramic class 2 (X7R, X5R) and class 1 (C0G)**
- X7R: ±15 % from -55 to +125 °C; tolerances ±5, ±10, ±20 %. Insulation resistance limit is, depending on size and value, 1000, 500 or 100 megohm·uF or an absolute cap of 10 to 100 Gohm. Loss tangent max 2.5 to 10 % — [KEMET X7R data sheet](https://content.kemet.com/datasheets/KEM_C1002_X7R_SMD.pdf)
- The X7R code says nothing about voltage. A 4.7 uF 16 V X7R 0805 at 12 V typically gives 1.53 uF (32.6 % of nominal). Same value in 1206: 73 %; in 1210: 88.5 %. A 1.0 uF 16 V X7R in 0805 keeps about 85 % — [Analog Devices article, archived copy](https://web.archive.org/web/2024/https://www.analog.com/en/resources/technical-articles/temperature-and-voltage-variation-ceramic-capacitor.html)
- **Citation trap:** the often-quoted 92.9 % loss (4.7 uF to 0.33 uF) in that article is a **Y5V** 0603 6.3 V part at 5 V, not X7R or X5R — [same article](https://web.archive.org/web/2024/https://www.analog.com/en/resources/technical-articles/temperature-and-voltage-variation-ceramic-capacitor.html)
- Murata confirms DC bias loss for high-dielectric types and states that C0G types have no DC bias characteristic — [Murata FAQ](https://www.murata.com/en-us/support/faqs/products/capacitor/mlcc/char/0005)
- Larger cases lose less capacitance under bias in class 2 parts — [Murata tutorial](https://www.mouser.com/pdfDocs/MurataHi-CapMLCCProductTutorial.pdf)
- Measured inductance of a 0.1 uF ceramic, by fixture method: 0805 about 0.92 to 1.05 nH, 1206 about 1.2 nH — [Kyocera AVX paper](https://kyocera-avx.com/docs/techinfo/CeramicCapacitors/parasitc.pdf)

**Film (polyester)**
- MKT470: ±5 or ±10 %; insulation above 15 000 Mohm up to 0.33 uF, and R·C above 5000 s for larger values; loss tangent max 60e-4 at 1 kHz and 120e-4 at 10 kHz — [Vishay MKT470 data sheet](https://www.vishay.com/docs/28112/mkt470.pdf)
- Self-inductance: at most about 1 nH per mm of lead length and capacitor length — [TDK film capacitor general information](https://www.tdk-electronics.tdk.com/download/537974/76160cdb800cf40be24ef767fe5082bb/pdf-generaltechnicalinformation.pdf)

### Inferences

Is 100 Mohm leakage right? (calculated from the guaranteed limits above, at rated voltage and 20 to 25 °C)

| Part | Worst-case leakage resistance | Model 100 Mohm |
|---|---|---|
| 1 uF X7R | 100 to 500 Mohm by size and voltage | Correct order; at or below the guaranteed minimum |
| 1 uF film | more than 5000 Mohm | Pessimistic by 50 times, harmless |
| 1 uF 50 V electrolytic | 50 V / 3 uA = 17 Mohm | Optimistic by 6 times |
| 100 uF 25 V electrolytic | 25 V / 25 uA = 1 Mohm | **Optimistic by 100 times** |

- Actual electrolytic leakage is usually lower than the limit, so 1 Mohm is a safe-side value, not a typical one.
- The model's self-discharge time constant at 100 uF is 100 Mohm × 100 uF = 10 000 s. The guaranteed limit corresponds to about 100 s. Long timers built with electrolytics will not match the simulation.

Is zero ESR right?

| Part | ESR | Effect of omitting it |
|---|---|---|
| 100 uF 25 V general purpose, 120 Hz | 2.1 ohm max, from 0.16 / (2π·120·100 uF) | Ripple and inrush current wrong |
| 100 uF 25 V low impedance, 100 kHz | 0.40 ohm max (impedance) | 0.4 V of extra ripple per ampere |
| 1 uF 50 V electrolytic, 100 kHz | 4.0 ohm max (impedance) | Useless as a fast decoupling part, but the model shows it as ideal |
| 1 uF film, 1 kHz | about 1 ohm max, from 60e-4 / (2π·1 kHz·1 uF), against 159 ohm of reactance | Negligible |
| 1 uF X7R | 16 ohm max at 1 kHz for the 10 % loss class; falls with frequency | Negligible in Phase 1 circuits |

| Real behavior | Model | Changes a design? | Simplest standard cover |
|---|---|---|---|
| Electrolytic ESR 0.03 to several ohm | none | **Yes**: supplies, bypassing | Series `R`. Add `series_resistance`; default 0.4 ohm for an electrolytic, about 10 mohm for a ceramic (the latter is my estimate) |
| Leakage scales with C·V | fixed `leakage_resistance: 1e8` | Yes for long timers and hold circuits | Same parallel `R`, but default from technology: `1/(0.01·C)` with C in uF and R in Mohm. 100 uF gives 1 Mohm |
| Polarity and voltage rating | non-polar, no rating | **Yes**: safety | Metadata `max_voltage` and `polarized`, with a warning above the rating or below about -1 V. No SPICE change |
| DC bias loss, class 2 | constant C | **Yes** for bulk capacitance near the rating | Phase 1: a warning. Later: a capacitance that depends on voltage, with data per part number |
| ±20 % electrolytic, ±10 % typical others | none | Yes for timing | Tolerance runs |
| ESL about 1 nH (chip), 1 nH/mm (film) | none | Not at Phase 1 speeds | Series `L`, later phase |

- The smallest useful step is one electrolytic variant (polarized, ESR, leakage from C) beside the current generic part.
- ESR also helps numerically in one respect: it limits the current when an ideal source charges a capacitor. This is my inference, not tested here.

### Gaps
- No opened manufacturer document gave electrolytic ESL in nH, nor a typical ESR for a named 1 uF X7R part. Murata's page only points to its SimSurfing tool. The 10 mohm default is therefore an estimate.
- The live Analog Devices page did not answer; the archived copy was used.
- TDK's note, which a search summary quoted as allowing 1.5 V reverse for under one second, could not be opened. Do not cite it.
- The X7R aging rate is not in the opened KEMET sheet, which refers to part-specific sheets.

## 4. Inductors

### Takeaway
1 ohm for 1 mH is **plausible only for a large part** and optimistic for common small radial ones, which are 2 to 12 ohm. The rated current (0.1 to 0.3 A) is the limit a user will meet first.

### Cited Findings
- Bourns RLB radial ferrite series, 1000 uH ±10 % — [Bourns RLB data sheet](https://www.mouser.com/datasheet/2/54/bourns_rlb-1159243.pdf):

| Part | DC resistance max | Rated current max | Self-resonance min |
|---|---|---|---|
| RLB0608-102KL | 11.5 ohm | 0.10 A | 1.8 MHz |
| RLB0912-102KL | 4.30 ohm | 0.20 A | 1.9 MHz |
| RLB1014-102KL | 4.10 ohm | 0.16 A | 0.90 MHz |
| RLB0812-102KL | 3.90 ohm | 0.12 A | 1.40 MHz |
| RLB0914-102KL | 2.10 ohm | 0.30 A | 1.3 MHz |
| RLB1314-102KL | 1.30 ohm | 0.31 A | 1.60 MHz |

- Resistance scales with inductance: in RLB0914, 10 uH is 0.048 ohm (2.7 A) and 100 uH is 0.28 ohm (1.0 A) — [Bourns RLB data sheet](https://www.mouser.com/datasheet/2/54/bourns_rlb-1159243.pdf)
- The sheet defines rated current by a temperature rise of 20 °C maximum and does not give a saturation current — [Bourns RLB data sheet](https://www.mouser.com/datasheet/2/54/bourns_rlb-1159243.pdf)

### Inferences
- Because one fixed `series_resistance: 1` does not follow the inductance, a user who sets 10 uH keeps 1 ohm (20 times too much) and one who sets 10 mH keeps 1 ohm (RLB1314-103KL is 12 ohm).
- Parallel capacitance implied by self-resonance is at most 8 to 15 pF for 1 mH (calculated from the minimum resonance).

| Real behavior | Model | Changes a design? | Simplest standard cover |
|---|---|---|---|
| 1.3 to 11.5 ohm at 1 mH | `series_resistance: 1` | **Yes**: gain, damping, losses | Same `L + R`. Change the default to about 2 ohm |
| Rated 0.1 to 0.3 A at 1 mH | none | **Yes**: overheating | `max_current` metadata plus warning |
| Saturation: inductance falls at high current | constant `L` | Yes for converters, no for filters and relays | Phase 1: warning above the rated current. Later: current-dependent flux |
| Self-resonance 1 to 2 MHz at 1 mH | none | Rarely at Phase 1 speeds, except the peak at switch-off | Parallel `C` of about 10 pF, later phase |

- On C6 (16 480 V peak): winding capacitance alone would not make that value realistic. The breakdown of the transistor is the real limit, which another note covers.

### Gaps
- No opened document gives saturation current for a 1 mH part. Distributor search summaries quote 0.65 A typical for RLB0914-102KL; that is not in the opened sheet and should not be cited.

## 5. Potentiometers

### Takeaway
1 ohm per side is a good ideal end resistance and avoids division by zero, but real end resistance is up to 1 % of the track (100 ohm for 10 kohm). The power limit is the important omission: a small 10 kohm control tolerates about 2.2 mA.

### Cited Findings
- 9 mm panel control PTV09: ±20 %; residual (end) resistance 500 ohm or ±1 % max; 0.05 W; 20 VDC or 50 VAC maximum; sliding noise 100 mV max; linear and audio tapers — [Bourns PTV09 data sheet](https://www.bourns.com/docs/Product-Datasheets/PTV09.pdf)
- Multi-turn trimmer 3296: ±10 %; absolute minimum resistance 1 % or 2 ohm max, whichever is greater; contact resistance variation 1 % or 3 ohm max, whichever is greater; 0.5 W at 70 °C falling to 0 W at 125 °C; 300 V max; ±100 ppm/°C — [Bourns 3296 data sheet](https://www.bourns.com/docs/Product-Datasheets/3296.pdf)

### Inferences
- Calculated full-track current limit at 10 kohm: 2.2 mA for 0.05 W and 7.1 mA for 0.5 W. When only part of the track conducts, the permitted total power falls in proportion, so the **current** limit is what applies. This is standard practice, not stated in the opened sheets.
- Example: a PTV09 used as a variable resistor in series with an LED at 20 mA exceeds its limit nine times. The model shows no problem.

| Real behavior | Model | Changes a design? | Simplest standard cover |
|---|---|---|---|
| End resistance up to 1 % or a few ohm | `1+R*position` on each side: 1 ohm | Slightly: the output may not reach 0 or full scale | Keep 1 ohm, or make it a parameter |
| Wiper contact resistance and noise | none in the wiper path | No for a voltage divider with a light load | One series `R` in the wiper, optional |
| ±10 or ±20 % total | exact | Only when used as a variable resistor | Tolerance runs |
| 0.05 to 0.5 W | none | **Yes** | Check each side's current against `sqrt(P/R)` |
| Audio taper | linear only | Yes for volume controls | Taper function on the control input, later phase |

### Gaps
- Neither sheet gives an explicit wiper current limit or a wiper resistance value.

## 6. Switches and push buttons

### Takeaway
A 1 ohm closed resistance is about 10 times higher than the guaranteed maximum for a new tactile switch, and bounce is absent. Bounce lasts about 1.6 ms on average in the best-known measurements, with a 5 ms data sheet maximum for a common tactile switch.

### Cited Findings
- Omron B3F tactile switch: 1 to 50 mA at 3 to 24 VDC; contact resistance 100 mohm max (initial value); insulation resistance 100 Mohm min at 250 VDC; bounce time 5 ms max — [Omron B3F data sheet](https://omronfs.omron.com/en_US/ecb/products/pdf/en-b3f.pdf)
- Measured bounce, 18 switch types pressed 300 times each: excluding two outliers, 16 switches averaged 1557 us with a maximum of 6200 us. One outlier took 11.3 ms to close once; the other bounced up to 157 ms on opening, though never over 20 us on closing — [Ganssle, A Guide to Debouncing](https://my.eng.utah.edu/~cs5780/debouncing.pdf)
- The same study saw pulses under 100 ns, and recommends a debounce period of 20 to 50 ms — [Ganssle, A Guide to Debouncing](https://my.eng.utah.edu/~cs5780/debouncing.pdf)

### Inferences
- At the 50 mA switch limit, 1 ohm drops 50 mV against at most 5 mV for a real new contact. At 1 A through a power switch it would be 1 V against about 0.1 V, enough to mislead.
- The open value of 1 Gohm (`1e-9` S) is within the guarantee of at least 100 Mohm.
- The 20 us simulation step can represent millisecond bounce but not the sub-microsecond pulses.

| Real behavior | Model | Changes a design? | Simplest standard cover |
|---|---|---|---|
| 0.1 ohm max | `closed_resistance: 1` | Yes above about 100 mA | Change the default to 0.1 ohm |
| Bounce, 1.6 ms average, 5 ms max | clean `tanh` transition | **Yes** for counters, latches and interrupts; no for lamps | Drive the existing control with a short on/off sequence. Optional `bounce_time`, default 0. No netlist change |
| 50 mA, 24 V rating | none | **Yes** | `max_current` metadata plus warning |

### Gaps
- No toggle or slide switch sheet could be opened (the C&K pages returned web pages, not documents), so their contact resistance is not covered.

## 7. Sources

### Takeaway
0.1 ohm with no limit is worse than a bench supply and better than any battery. It has no safety behavior. A resistance per source type, plus a current limit, would cover almost all cases.

### Cited Findings
- Fresh AA alkaline: near 0.25 ohm; fresh CR2032: near 10 ohm (worked example 9 ohm). CR2032 resistance rises during discharge — [Energizer lithium coin manual](https://data.energizer.com/wp-content/uploads/2026/05/Lithium-Coin-app-manual-0526.pdf)
- Fresh alkaline cylindrical cells: about 0.15 to 0.30 ohm depending on size, rising with discharge and with cold — [Energizer alkaline manual](https://data.energizer.com/pdfs/alkaline_appman.pdf)
- 9 V alkaline: two Duracell sheets disagree. Older MN1604: 1.812 ohm at 1 kHz — [Duracell MN1604 (6LR61)](https://hallaweb.jlab.org/tech/Detectors/public_html/manuals/data_sheets-manuals/D-F/D/duracell/MN1604.pdf). A different construction (6LP3146): 3.050 ohm at 1 kHz — [Duracell MN1604 (6LP3146)](https://www.mouser.com/datasheet/2/490/Duracell_MN1604_6LP3146_US_CT1_6LP3146-2949769.pdf)
- 1 kHz impedance misses part of the ionic resistance and so tends to understate the effective value — [Energizer alkaline manual](https://data.energizer.com/pdfs/alkaline_appman.pdf)
- Bench supply, Rigol DP800 family: load regulation below 0.01 % + 2 mV in voltage and below 0.01 % + 250 uA in current, with adjustable overvoltage and overcurrent protection — [Rigol DP800 data sheet](https://cdn.shopify.com/s/files/1/0268/7746/0673/files/DP800_Series.pdf)
- USB 2.0: 4.75 to 5.25 V from self-powered hubs; less than 100 mA at power-up and at most 500 mA from an upstream port for a bus-powered hub — [TI TPS2062A data sheet](https://ti.com/document-viewer/TPS2062A/datasheet/GUID-47871CC4-0E10-4781-9C7A-9C2BC5A67102)
- Function generator EDU33210: 50 ohm nominal output; 10 Vpp into 50 ohm and 20 Vpp into an open circuit; ±5 VDC minus peak AC into 50 ohm; output turns off on overload and survives a short to ground; connector shell tied to the chassis — [Keysight EDU33210 data sheet](https://www.farnell.com/datasheets/3198741.pdf)

### Inferences

| Source | Real | Short-circuit current (calculated) | Model default |
|---|---|---|---|
| 1 AA | 1.5 V, 0.15 to 0.30 ohm | 5 to 10 A | 0.1 ohm |
| 4 AA in series | 6 V, 0.6 to 1.2 ohm | 5 to 10 A | 0.1 ohm |
| 9 V alkaline | 1.8 to 3.05 ohm, fresh | 3 to 5 A | 0.1 ohm gives 90 A |
| CR2032 | 3 V, about 10 ohm | 0.3 A | 0.1 ohm gives 30 A |
| Bench supply, 5 V 1 A setting | about 2.5 mohm (2.5 mV per ampere) | limited to the set current | 50 A |
| USB 2.0 port | 4.75 to 5.25 V | 0.5 A budget; how a port cuts off varies | 50 A |
| Function generator | 50 ohm | 0.2 A for 10 V open circuit | 0.1 ohm |

- The 50 ohm matters most: 5 V open circuit becomes 2.5 V into 50 ohm and 4.76 V into 1 kohm. Driving an LED or a transistor base straight from the model source gives currents a real generator cannot supply.
- An LED connected directly to a CR2032 works in reality because of the cell's resistance. The model shows a much larger current.
- `pulse_source` edges are 1/1000 of the high or low time, so 0.5 ms with the default 0.5 s. Real edges do not scale with the period. This matters only when the edge itself is studied.

| Real behavior | Model | Changes a design? | Simplest standard cover |
|---|---|---|---|
| Battery 0.15 to 10 ohm | `internal_resistance: 0.1` | **Yes** | Same `V + R`. Presets: AA 0.25, 9 V 2, CR2032 10 ohm |
| Current limit | none | **Yes** | First step: warn above `max_current`. Full step: constant-current behavior with a behavioral source |
| Generator 50 ohm | `ac_source` and `pulse_source` 0.1 ohm | **Yes** | Change the default to 50 ohm, or offer an ideal and a generator preset |
| Discharge (voltage falls, resistance rises) | none | Only for run-time estimates | Later phase |

### Gaps
- The USB specification itself was not opened; the figures come from a TI data sheet. No opened source gives a USB port's actual trip current.
- The Energizer E91 (AA) and CR2032 product sheets returned web pages, so the manuals were used.

## 8. Multimeter and oscilloscope

### Takeaway
The voltmeter input (10 Mohm) is right. The ammeter shunt (0.01 ohm) is optimistic by 3 times on the ampere range, 180 times on mA and 10 000 times on uA. The oscilloscope matches a 10x probe at DC, but lacks its 10 to 20 pF and lets the user float the reference, which a mains-powered instrument does not allow.

### Cited Findings
- Fluke 87V voltage inputs: 10 Mohm, less than 100 pF, nominal — [Fluke 83V/87V specifications](https://www.farnell.com/datasheets/2830418.pdf)
- Fluke 87V burden voltage, typical: 100 uV/uA (600 and 6000 uA ranges), 1.8 mV/mA (60 and 400 mA ranges), 0.03 V/A (6 and 10 A ranges). Fuses: 0.44 A on the mA/uA input, 11 A on the A input. The 400 mA range is continuous to 400 mA — [Fluke 83V/87V specifications](https://www.farnell.com/datasheets/2830418.pdf)
- Fluke 87V resistance function: open-circuit test voltage below 7.3 V DC; typical short-circuit current 1 mA on 600 ohm, 100 uA on 6 kohm, 10 uA on 60 kohm. Diode function: below 3.9 V DC, 0.6 mA typical — [Fluke 83V/87V specifications](https://www.farnell.com/datasheets/2830418.pdf)
- Oscilloscope input without a probe: 1 Mohm ±2 % in parallel with 14 pF ±2 pF — [Tektronix TBS1000C data sheet](https://static.chipdip.ru/lib/778/DOC005778568.pdf). Older series: 1 Mohm with 20 pF — [Tektronix TDS1000C-EDU data sheet](https://www.farnell.com/datasheets/1703044.pdf)
- 10x passive probe with oscilloscope: 10 Mohm ±1.5 %, less than 12 pF — [Tektronix TPP0100 instructions](https://www.farnell.com/datasheets/2674384.pdf). Other models: P6106A 10 Mohm 11 pF; P6139A 10 Mohm 8 pF; 1x P6101B 1 Mohm 100 pF — [Tektronix ABCs of Probes](https://xdevs.com/doc/Tektronix/abc_Probes.pdf)
- An 11 pF probe tip has about 290 ohm of reactance at 50 MHz — [Tektronix ABCs of Probes](https://xdevs.com/doc/Tektronix/abc_Probes.pdf)
- "Connect probe ground leads to earth ground only." Connecting one to an elevated point is a direct short to ground; defeating the instrument's ground is called unsafe and a possibly deadly shock hazard. Battery-powered instruments designed for floating use are the exception — [Tektronix ABCs of Probes](https://xdevs.com/doc/Tektronix/abc_Probes.pdf)

### Inferences

| Range | Real resistance | Model | Effect at a typical current |
|---|---|---|---|
| uA | 100 ohm | 0.01 ohm | 0.5 V lost at 5 mA; can stop a 3.3 V circuit from starting |
| mA | 1.8 ohm | 0.01 ohm | 36 mV at 20 mA; 0.72 V at 400 mA |
| A | 0.03 ohm | 0.01 ohm | 30 mV at 1 A, minor |

- Model ohmmeter: the test source is `(1-V)*1e-4`, that is 1 V open circuit and 100 uA into a short. This is plausible (the current equals Fluke's 6 kohm range) but gentler than a real meter, so it will not turn on a silicon junction fully or light an LED, while a real one might.
- Probe pole: 12 pF with a 1 Mohm source gives 13 kHz and with 100 kohm gives 133 kHz. It is invisible at audio frequency with source resistance below about 10 kohm.
- The model has one `reference` for both channels, which matches real oscilloscopes, whose channels share ground.
- The model ties that reference to circuit ground only through 1e12 ohm. The netlist compiler grounds it when the lead is unconnected (`modules/schematic/src/NetlistCompiler.cpp`, line 82). If the user clips it to any other node, the model measures correctly, while a real mains-powered oscilloscope would short that node to earth **if the circuit is also earth-referenced**. A battery-powered circuit, or one with an isolated supply, is not shorted.

| Real behavior | Model | Changes a design? | Simplest standard cover |
|---|---|---|---|
| Voltmeter 10 Mohm, under 100 pF | `input_resistance: 1e7` | No | Keep |
| Burden by range | `shunt_resistance: 0.01` | **Yes**, below about 400 mA | Range selection: 100, 1.8 and 0.03 ohm. Minimum: default 1.8 ohm with documentation |
| Fuse 0.44 A or 11 A | none | It teaches a common mistake: ammeter across a supply | Overcurrent warning |
| Probe 10 Mohm, 8 to 12 pF | `input_resistance: 1e7`, no capacitance | Yes with high-impedance or fast nodes | Parallel `C` of 12 pF per channel |
| Reference lead earthed | floating, 1e12 ohm | **Yes** for safety; does not change correct measurements | Do not force ground. Show a warning when `reference` is on a net other than circuit ground |

### Gaps
- Only one meter (a professional model) was read in detail. Low-cost meters commonly have a higher burden, but no such sheet was opened.
- The shorting current of a floated reference lead depends on the supply's earth connection, which the simulator has no concept of. The warning needs careful wording.

## 9. Recommended changes by phase (inference, for the report writer)

### Takeaway
Most gains need no new SPICE models: better defaults, a few parameters and one generic rating check cover priorities 1 to 6 except DC bias.

### Cited Findings
- No additional sources. Each value below is sourced in sections 2 to 8.

### Inferences

**Phase 1, defaults only (one-line edits per descriptor)**

| Descriptor | Now | Proposed |
|---|---|---|
| `inductor.series_resistance` | 1 ohm | 2 ohm at 1 mH |
| `switch`, `push_button` `closed_resistance` | 1 ohm | 0.1 ohm |
| `ac_source`, `pulse_source` `internal_resistance` | 0.1 ohm | 50 ohm (product decision: ideal source or real generator) |
| `multimeter.shunt_resistance` | 0.01 ohm | 1.8 ohm, or per range |

Changing defaults can break existing tests and reference circuits that assume the old values. Each needs the developer's approval under the project rules.

**Phase 1, small additions**
1. Electrolytic capacitor: `series_resistance`, leakage derived from C, polarity.
2. Optional rating metadata (`max_power`, `max_current`, `max_voltage`) and one check after simulation that emits warnings.
3. Source presets (AA, 9 V, CR2032, USB, bench).
4. 12 pF per oscilloscope channel, and a warning for a non-ground reference.

**Later phases**
1. Tolerance analysis (worst case or Monte Carlo).
2. Class 2 DC bias curves per part number.
3. Inductor saturation and winding capacitance.
4. Contact bounce as an option; constant-current supply behavior.
5. Temperature coefficients; ESL; battery discharge.

### Gaps
- Convergence and real-time speed with these changes are untested. Small series resistances and 12 pF with 10 Mohm add short time constants, so measure before adopting them.
- Whether a default should represent an ideal part or a typical real one is a product decision for the developer.
