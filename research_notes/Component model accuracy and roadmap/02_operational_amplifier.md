# Operational amplifier: real behavior and macromodel practice

Access date 2026-12-24. "Typ" is a data sheet typical value (not guaranteed); "min/max" is a guaranteed limit at the stated condition. "Simulated" means run by this researcher in the project's own ngspice worker (release build); it is not a measurement of a real part. Values "read from a plot" are approximate.

Short names for the documents opened in full text:

- LM358 DS = [TI SLOS068AB, Oct 2024](https://www.ti.com/lit/ds/symlink/lm358.pdf) (old LM358/LM358A in section 5.7, LM358B/BA in 5.5)
- MCP600x DS = [Microchip DS20001733L](https://ww1.microchip.com/downloads/en/DeviceDoc/MCP6001-1R-1U-2-4-1-MHz-Low-Power-Op-Amp-DS20001733L.pdf)
- SLOA277B = [TI, Application Design Guidelines for LM324 and LM358 Devices](https://www.ti.com/lit/an/sloa277b/sloa277b.pdf)
- SBOA027 = [Burr-Brown/TI AB-046, Operational Amplifier Macromodels: A Comparison](https://www.ti.com/lit/an/sboa027/sboa027.pdf)
- AN48 = [Linear Technology AN48, Using the LTC Op Amp Macromodels, 1991](https://xdevs.com/doc/Linear/AppNotes/AN48%20-%20Using%20the%20LTC%20Op%20Amp%20Macromodels.pdf) (third-party mirror; Linear Technology is now part of Analog Devices)
- MCP6001 model = [Microchip MCP6001.txt REV F, copy in a public git repository](https://git.c3pb.de/c3pb/heizung/-/commit/2cd8fd839a37f1cf54de48027533ae27cbf4b4ae.diff) (the Microchip download returned HTTP 403, so this copy was not compared with the current official file)
- TL072 DS = [TI SLOS080W, July 2025](https://www.ti.com/lit/ds/symlink/tl072.pdf)

## Are claims C9, C10, C11 and C18 correct?

### Takeaway
C11 is confirmed. C9, C10 and C18 are partly right: the numbers are real, but C9 and C10 compare one hybrid model with two different parts, and C18 understates the mix (four parts, not two). The largest new finding is that the existing tests run the amplifier at +/-9 V, which exceeds the 7.0 V absolute maximum of the MCP6002, while expecting an output swing that an LM358 cannot give. No part in this study fits both.

### Cited Findings

| Claim | Verdict | Evidence |
|---|---|---|
| C9: 4.55 V in the model; LM358 guarantees only about 3.5 V | **Partly right** | Old LM358: drop from the positive rail **max 1.5 V at VS = 5 V, RL >= 2 kohm, 25 C**, so 3.5 V is guaranteed, but only for 2 kohm or more. The claim used 1 kohm, outside that condition. No typical is given in that row. — [LM358 DS 5.7](https://www.ti.com/lit/ds/symlink/lm358.pdf) |
| | | LM358B: drop **1.35 V typ / 1.42 V max at 50 uA; 1.4 / 1.48 V at 1 mA; 1.5 / 1.61 V at 5 mA** (the 5 mA row is "specified by characterization only"). — [LM358 DS 5.5](https://www.ti.com/lit/ds/symlink/lm358.pdf) |
| | | The 4.8 V input also breaks the LM358 input range: guaranteed common mode is V- to V+ - 1.5 V at 25 C (3.5 V here), V+ - 2 V over temperature. — [LM358 DS 5.5 and 5.7](https://www.ti.com/lit/ds/symlink/lm358.pdf) |
| | | For an MCP6002 the model is slightly **pessimistic**: headroom is about 40 mV at 1 mA and 400 mV at 10 mA (typ, read from Figure 2-14). — [MCP600x DS](https://ww1.microchip.com/downloads/en/DeviceDoc/MCP6001-1R-1U-2-4-1-MHz-Low-Power-Op-Amp-DS20001733L.pdf) |
| C10: 50 mA in the model; MCP6002 23 mA typ at 5.5 V | **Partly right**: the figures are correct, the generalization is not | MCP6002: +/-23 mA **typ** at 5.5 V, +/-6 mA typ at 1.8 V, no min or max. Absolute maximum current at output and supply pins is +/-30 mA. — [MCP600x DS](https://ww1.microchip.com/downloads/en/DeviceDoc/MCP6001-1R-1U-2-4-1-MHz-Low-Power-Op-Amp-DS20001733L.pdf) |
| | | LM358: +/-40 mA typ, **+/-60 mA max** (VS = 10 V, VO = VS/2). LM358B: the same figures at VS = 20 V. So 50 mA is plausible for an LM358. — [LM358 DS](https://www.ti.com/lit/ds/symlink/lm358.pdf) |
| C11: no quiescent current in the model; LM358 0.35 mA, MCP6002 0.1 mA | **Confirmed** | LM358: 350 uA typ, 600 uA max per amplifier (5 V); 500 uA typ, 1000 uA max at 30 V. LM358B: 300 uA typ, 460 uA max at 5 V. — [LM358 DS](https://www.ti.com/lit/ds/symlink/lm358.pdf) |
| | | MCP6002: 50 min, 100 typ, 170 max uA per amplifier at 5.5 V. — [MCP600x DS](https://ww1.microchip.com/downloads/en/DeviceDoc/MCP6001-1R-1U-2-4-1-MHz-Low-Power-Op-Amp-DS20001733L.pdf) |
| C18: defaults mix two parts | **Partly right, worse than stated** | See the default-by-default table in the "Which real part" section |

- The LM358 short circuit is tolerated only to ground, one amplifier per package, VS <= 15 V; shorts to the supply "can cause excessive heating and eventual destruction". — [LM358 DS 5.1](https://www.ti.com/lit/ds/symlink/lm358.pdf)
- The LM358 has no thermal shutdown. — [SLOA277B 3.4](https://www.ti.com/lit/an/sloa277b/sloa277b.pdf)
- MCP600x absolute maximum supply is 7.0 V; operating range is 1.8 to 6.0 V. — [MCP600x DS](https://ww1.microchip.com/downloads/en/DeviceDoc/MCP6001-1R-1U-2-4-1-MHz-Low-Power-Op-Amp-DS20001733L.pdf)

### Inferences
- C9 restated: "At 5 V with 2 kohm or more to ground, an LM358 is guaranteed to reach only 3.5 V. At 1 kohm about 3.5 to 3.6 V is typical (interpolated between the 1 mA and 5 mA rows of the LM358B), not guaranteed for the old part. An MCP6002 would typically reach about 4.8 V."
- The model's short-circuit current is supply voltage divided by 100 ohm, because the output resistor is the only limit: 50 mA at 5 V, and by the same equation 90 mA at +/-9 V to ground. Real parts limit the current with a circuit, so it does not grow this way.
- `OpAmpTests.OutputIsLimitedByItsSupplies` expects more than 8.5 V from a 9 V supply. An LM358 is about 1.35 V short of the rail even at light load, so it would give about 7.65 V. An MCP6002 cannot be used at 18 V. The test checks the model's design, not a part.

### Gaps
- The old LM358 table gives no typical value for the 5 V swing. Figure 5-46 of the data sheet shows about 1.2 V at microamps and about 1.3 to 1.5 V between 1 and 10 mA (plot, typical).
- MCP6002 short-circuit current has no guaranteed limits.

## What exactly is the LM358 output swing?

### Takeaway
High side: always about 1.2 to 1.6 V below the positive supply, even with almost no load, because of a Darlington output. Low side: close to the negative rail only if the load itself pulls down or the sink current is below roughly 12 to 30 uA; otherwise the output stays at about 0.6 to 1 V.

### Cited Findings

| Condition | Old LM358 | LM358B |
|---|---|---|
| High side, 5 V | max 1.5 V, RL >= 2 kohm; no typ | 1.35 typ/1.42 max at 50 uA; 1.4/1.48 at 1 mA; 1.5/1.61 at 5 mA |
| High side, 30 V | RL = 2 kohm: max 4 V (0 to 70 C); RL >= 10 kohm: 2 V typ, 3 V max | same rows as above, 5 to 36 V |
| Low side, load to V- | 5 mV typ, 20 mV max (5 V, RL <= 10 kohm) | 5 mV typ, 20 mV max |
| Low side, sinking | sinks 12 uA min, 30 uA typ at 200 mV | 100 mV typ/150 max at 50 uA; **0.75 V typ/1 V max at 1 mA** |
| Output current | source 20 mA min, 30 typ; sink 10 min, 20 typ (15 V) | the same |

All rows — [LM358 DS 5.5 and 5.7](https://www.ti.com/lit/ds/symlink/lm358.pdf).

- The high level is "significantly lower than the VCC power rail, regardless of the load sourcing current", and the drop does not depend on the supply voltage. — [SLOA277B 3.3](https://www.ti.com/lit/an/sloa277b/sloa277b.pdf)
- For sinking, a weak current sink holds the output low; above it, a PNP follower takes over, but only once the output is at about 600 mV. — [SLOA277B 3.1](https://www.ti.com/lit/an/sloa277b/sloa277b.pdf)

### Inferences
- The low-side effect is as important as the 1.5 V one and easier to miss: an LM358 on 5 V that must pull down a 1 kohm load tied to +5 V stops at about 0.8 V, enough to keep an NPN base or an LED partly on.

### Gaps
- None relevant.

## Which effects do recognized macromodels include, and which do they say are not modeled?

### Takeaway
Even the 1974 Boyle macromodel includes quiescent current, short-circuit current and output swing limits. The present model omits the first and has no independent control of the others, so it is below the oldest recognized practice on exactly these points. Vendors also state that distortion, part-to-part variation and behavior outside the normal range are not covered.

### Cited Findings
- **Boyle includes**: slew rate, unity gain frequency, one or two poles, simplified AC output resistance, quiescent current, short-circuit current, maximum and minimum output swing, input bias current, CMRR, DC output resistance. — [SBOA027](https://www.ti.com/lit/an/sboa027/sboa027.pdf)
- **Boyle does not include**: temperature, input common-mode range, offset voltage and current, input protection, power supply rejection, noise, THD, input impedance, good AC output resistance, supply current against supply voltage. — [SBOA027](https://www.ti.com/lit/an/sboa027/sboa027.pdf)
- Boyle has several ground references. The multiple pole/zero (MPZ) type has none and draws the output current from the supply nodes, "useful when power supply requirements are evaluated". It still lacks temperature, supply rejection, noise and THD, and models common-mode range poorly. — [SBOA027](https://www.ti.com/lit/an/sboa027/sboa027.pdf)
- **Microchip MCP6001 model, "Supported"**: typical performance from -40 to 125 C; DC, AC, transient and noise; offsets, DC PSRR and CMRR, input impedance, open-loop gain, voltage ranges, supply current; temperature effects on bias, quiescent and short-circuit current, saturation and slew rate. — [MCP6001 model](https://git.c3pb.de/c3pb/heizung/-/commit/2cd8fd839a37f1cf54de48027533ae27cbf4b4ae.diff)
- **"Not Supported"**: some variation against supply voltage, Monte Carlo and process variation, distortion, "behavior outside normal operating region". — [MCP6001 model](https://git.c3pb.de/c3pb/heizung/-/commit/2cd8fd839a37f1cf54de48027533ae27cbf4b4ae.diff)
- **TI LM358 family**: only models "dated 2018 or later" include the crossover delay. TI also reports that the LM2904 model "fights" a pull-up resistor on the output when "real-world devices will not do so". — [SLOA277B 4.4 and section 5](https://www.ti.com/lit/an/sloa277b/sloa277b.pdf)
- **Output impedance** is "often not modeled correctly", which spoils stability results; TI advises checking it against the data sheet. — [TI E2E, Trust, but verify](https://e2e.ti.com/blogs_/archives/b/precisionhub/posts/spice-op-amp-macromodels-trust-but-verify)
- **Linear Technology** models give "typical baseline specs", and "certain aspects of performance may not be modeled fully". — [AN48](https://xdevs.com/doc/Linear/AppNotes/AN48%20-%20Using%20the%20LTC%20Op%20Amp%20Macromodels.pdf)
- The MCP6001 file is licensed "solely and exclusively" for use on Microchip products. — [MCP6001 model](https://git.c3pb.de/c3pb/heizung/-/commit/2cd8fd839a37f1cf54de48027533ae27cbf4b4ae.diff)

### Inferences
- That license looks incompatible with redistribution inside a GPLv3 project (not legal advice). Write our own model from data sheet numbers; do not copy vendor files.
- The recent change that draws output current from the supplies follows the better of the two classic approaches (MPZ rather than Boyle).

### Gaps
- The original Boyle paper (IEEE JSSC SC-9, no. 6, 1974, pp. 353-364) was not opened; no free copy was found. Its contents are cited through SBOA027 and AN48.
- Analog Devices MT-099 and RAQ issue 47 did not respond (several attempts). Search summaries attribute to RAQ 47 that macromodels cover about 50 to 75 % of the parameters: **not verified, do not cite**.
- TI's current LM358B SPICE file was not opened.

## What do manufacturers say about the limits of simulation?

### Takeaway
Microchip, Burr-Brown/TI and Linear Technology all say in writing that simulation does not replace a bench test.

### Cited Findings
- Microchip: the model is "an initial design tool. Bench testing is a very important part of any design and cannot be replaced with simulations." Results "need to be validated by comparing them to the data sheet". The model is not verified outside the data sheet range. — [MCP600x DS 5.1](https://ww1.microchip.com/downloads/en/DeviceDoc/MCP6001-1R-1U-2-4-1-MHz-Low-Power-Op-Amp-DS20001733L.pdf)
- Burr-Brown/TI: "it is not recommended that circuit simulation replace the bread board", although many costly problems can be found early. — [SBOA027](https://www.ti.com/lit/an/sboa027/sboa027.pdf)
- Linear Technology: use of the models "is not suggested as a replacement for breadboarding. Simulation should be used as a forerunner or a supplement to traditional lab testing." — [AN48](https://xdevs.com/doc/Linear/AppNotes/AN48%20-%20Using%20the%20LTC%20Op%20Amp%20Macromodels.pdf)

### Inferences
- A model that states its part, its supported effects and its unsupported effects, as the Microchip header does, is accepted practice and cheap to copy: a text field in the component description.

### Gaps
- None relevant.

## Table of effects: real part, model, consequence, implementation

### Takeaway
Five gaps change ordinary designs: output swing, supply range, input common-mode range (LM358), output impedance with capacitive load, and quiescent current for batteries. Noise, drift, CMRR and PSRR matter only in precision or low-level circuits.

### Cited Findings
Real-part figures are from the LM358 DS, MCP600x DS, TL072 DS and SLOA277B linked at the top; 25 C and typical unless marked. "Model" is `assets/library/op_amp.json`.

| Effect | LM358 / LM358B | MCP6001/2/4 | Model | Changes a real design? | Usual implementation |
|---|---|---|---|---|---|
| Output swing | see the swing section | 25 mV max from each rail (RL 10 kohm to VDD/2, 5.5 V); ~40 mV per mA (plot) | reaches the rail minus 100 ohm x I | **Yes** | clamp to rail minus offset, plus a resistance |
| Short circuit | 40 mA typ, 60 max | 23 mA typ at 5.5 V, 6 mA at 1.8 V | supply / 100 ohm | **Yes** when driving LEDs, bases, relays | tanh-limited output current |
| Quiescent current | 350/600 uA; B 300/460 uA | 100 uA, 170 max | 0 | **Yes** on battery, otherwise small | current source between supply pins |
| Supply range | 3 to 30 V (B: 36 V); abs. max 32 (B: 40) V | 1.8 to 6.0 V; abs. max 7.0 V | unlimited, no check | **Yes, destroys the part** | not in SPICE: a rule or warning |
| Input common mode | V- to V+ - 1.5 V (2 V over temperature) | VSS - 0.3 to VDD + 0.3 V | unlimited | **Yes** for LM358 buffers | input stage clamp, or a warning |
| Phase reversal | possible below V- - 0.3 V; undefined with both inputs above range | none by design | never | Rare; damaging in comparators and sensors | warning is better than modeling |
| Input bias | 20 nA, 250 max; B 10 nA, 35 max (flows out) | 1 pA; 1.1 nA at 125 C | only 1 Gohm differential | **Yes** with resistors of ~100 kohm or more (LM358): 250 nA x 100 kohm = 25 mV | two current sources |
| Offset | 3 mV, 7 max; A 2, 3 max; B 0.3, 3 max | +/-4.5 mV limits, no typ | fixed +2 mV | **Yes** at high DC gain; sign varies in reality | voltage source |
| Offset drift | 7 uV/C; B 3.5, 11 max | 2 uV/C | none | Precision only | temperature coefficient |
| Gain | 100 V/mV, 25 min; B 140, 70 min | 112 dB (400 V/mV), 88 dB min | 100 V/mV | Rarely | R at the dominant pole |
| GBW | 0.7 MHz; B 1.2 | 1.0 MHz | 1 MHz | **Yes**; no min is guaranteed | Gm/C |
| Slew rate | 0.3 V/us; B 0.5 | 0.6 V/us | 0.5 V/us | **Yes** for large signals | limited charging current |
| Phase margin | B 56 deg at 20 pF | 90 deg; 45 deg at 500 pF | ~90 deg, no second pole | See next row | extra poles, or true output resistance |
| Capacitive load | B 100 pF | R_ISO advised above 100 pF at G = +1 | 100 ohm only | **Yes** (cables, ADC inputs, "filter" capacitors at the output) | realistic open-loop output resistance |
| Output impedance | B 300 ohm open loop at 1 MHz | not in the data sheet | 100 ohm | Through capacitive load | separate from the swing resistance |
| CMRR / PSRR | 80 dB (65 min) / 100 dB (65 min) | 76 dB (60 min) / 86 dB | infinite | Precision, or a noisy supply | controlled source in the offset |
| Crossover | class B: dead time ~3 VBE / slew rate, 6.7 us for LM358 | not reported as a problem | none | **Yes** for LM358 audio or >1 kHz with load to mid-supply | dead band between source and sink |
| Noise | 40 nV/rtHz at 1 kHz | 28 nV/rtHz at 1 kHz | none | Low-level signals only; transient runs do not show it | noise sources, .noise analysis |

TL072 for contrast (old die): 3 mV typ offset (10 max for C grade), 65 pA bias, 20 V/us, 3 or 5.25 MHz depending on package, 1.4 mA per amplifier, 125 ohm open-loop output impedance, swing +/-12 V min and +/-13.5 V typ at +/-15 V, guaranteed common mode +/-11 V. — [TL072 DS](https://www.ti.com/lit/ds/symlink/tl072.pdf)

### Inferences
- **Capacitive load is too optimistic.** Simulated step overshoot of the present model as a follower: 0.7 % at 500 pF, 8.6 % at 1 nF, 51 % at 10 nF. With the output resistance set to 300 ohm: 15 % at 500 pF; 750 ohm: 33 %. A 45 degree phase margin (MCP6002 at 500 pF) corresponds to about 23 % in second-order theory. Solving 45 degrees at 500 pF with GBW 1 MHz gives an effective output resistance near **450 ohm** (derived, not a data sheet value).
- So one 100 ohm resistor cannot be right for an MCP6002: swing near the rail wants about 40 ohm and stability about 450 ohm. They need separate elements.
- Step size matters little here: 10 nF overshoot was 55 % with 20 us and 51 % with 50 ns steps, although the shape at 20 us is coarse.

### Gaps
- Sensitivity of the capacitive-load result to the real parts' higher poles was not studied.

## Which named real part fits the defaults, and what is the minimum change?

### Takeaway
The MCP6002 family is the closest fit. Making the model faithful to it needs new numbers, one line replaced and one line added, but the library must then warn above 6 V. A faithful LM358 needs a different output stage and an input-range check, so it should be a second component, not a parameter set.

### Cited Findings

| Default | Matches | Does not match |
|---|---|---|
| gain 100 000 | LM358 typ exactly | MCP6002 400 000 (112 dB), LM358B 140 000 |
| 1 MHz | MCP6002 typ exactly | LM358 0.7, LM358B 1.2 |
| 0.5 V/us | LM358B typ exactly | MCP6002 0.6, LM358 0.3 |
| 2 mV offset | LM358A typ exactly | LM358 3, LM358B 0.3; MCP6002 only has +/-4.5 limits |
| rail-to-rail output | MCP6002 | all LM358 |
| 100 ohm | none (TL072 is 125, open loop) | LM358B 300; MCP6002 ~40 near the rail |
| any supply voltage | none | all |

Sources: [LM358 DS](https://www.ti.com/lit/ds/symlink/lm358.pdf), [MCP600x DS](https://ww1.microchip.com/downloads/en/DeviceDoc/MCP6001-1R-1U-2-4-1-MHz-Low-Power-Op-Amp-DS20001733L.pdf), [TL072 DS](https://www.ti.com/lit/ds/symlink/tl072.pdf).

### Inferences

**MCP6002, minimum change (simulated, runs in the worker):**

1. Defaults: gain 400 000, 1 MHz, 0.6 V/us. The offset stays a user choice within +/-4.5 mV.
2. Replace the output resistor by a limited current: `B o k I=0.023*tanh(V(o,k)/(40*0.023))`.
3. Add quiescent current: `B vp vn I=1e-4*tanh(max(V(vp,vn),0))`.
4. Outside SPICE: warn if the supply is above 6.0 V (error above 7.0 V) or below 1.8 V.

**LM358, larger change (prototype, simulated):** 0.7 MHz, 0.3 V/us, 350 uA, and an output stage with separate source and sink paths. The source acts only below `drive - 1.3 V`, the PNP sink only above `drive + 0.65 V`, plus a constant 30 uA sink:

`B 0 k I=0.04*tanh(max(V(g)-1.3-V(k),0)/1.6)-0.02*tanh(max(V(k)-0.65-V(g),0)/0.8)-3e-5*tanh(max(V(k)-V(vn),0)/0.05)`

The same line yields the swing, the low-side limit, the current limit and the crossover dead time. Still missing: input common-mode range, bias current, and 300 ohm output impedance.

Results at 5 V, follower:

| Test | Present | MCP6002 candidate | LM358 candidate | Data sheet |
|---|---|---|---|---|
| 4.8 V in, 1 kohm to ground | 4.55 V | 4.80 V | 3.56 V | MCP ~4.8 (plot); LM358 ~3.5 to 3.6 |
| 4.8 V in, 10 kohm to ground | 4.80 V | 4.80 V | 3.69 V | LM358 >= 3.5 (max drop 1.5 V) |
| Output shorted to ground | 50 mA | 23.0 mA | 39 mA | 23 typ; 40 typ |
| 50 mV in, 1 kohm to +5 V | 0.45 V | 0.20 V | 0.82 V | LM358B 0.75 typ at 1 mA |
| 50 mV in, 300 kohm to +5 V | 52 mV | 50 mV | 50 mV | LM358 near the rail below ~30 uA |
| Supply current, 2.5 V out, 100 kohm | 0.025 mA | 0.125 mA | 0.375 mA | quiescent + load |
| 10 kHz, 1 V peak, 2.7 kohm to mid-supply, +/-5 V: worst error | 12 mV | 10 mV | 445 mV | LM358 flattens for ~6.7 us |

- The short-circuit value of the MCP6002 candidate is constant with supply; the real one falls to 6 mA at 1.8 V.
- The MCP6002 candidate with 40 ohm is even more optimistic with capacitive loads (0 % overshoot at 500 pF against a 45 degree real margin). A separate ~450 ohm small-signal resistance is the next step if stability is to be trusted.
- Recommended order: (1) choose the part and fix the numbers, (2) swing, current limit and quiescent current, (3) supply and input range warnings, (4) LM358 as a second component, (5) output resistance for stability.
- The choice is a product decision. MCP6002 suits 3.3 V and 5 V boards but forbids 9 V and 12 V supplies; LM358 covers those but is not rail-to-rail. Existing tests at +/-9 V would need an explicit developer decision, because project rules forbid changing tests to fit code.

### Gaps
- Candidates were checked on DC, a small step and one sine only: no oscillators, comparators, large networks or convergence stress. They are evidence of feasibility, not finished models.
- The ngspice manual section on B sources was not successfully read (the manual PDF returned 403 and the HTML pages retrieved did not include that text), so there is no citation on convergence of `max` or `tanh`.

## What must a real board have that a simulator could check?

### Takeaway
Most board rules for op-amps are netlist checks (ERC), not simulation: unused amplifiers, missing decoupling, supply range, and capacitors directly at the output.

### Cited Findings
- **Unused amplifiers**: floating pins cause unpredictable behavior. Configure as a follower with the input at a voltage inside the input and output ranges; grounding the input of a single-supply follower saturates the output and can raise the current above the maximum. — [TI SBOA204A](https://www.ti.com/lit/an/sboa204a/sboa204a.pdf)
- Microchip gives the same follower with a divider, or a comparator connection with fewer parts that may draw more current. — [MCP600x DS 4.5](https://ww1.microchip.com/downloads/en/DeviceDoc/MCP6001-1R-1U-2-4-1-MHz-Low-Power-Op-Amp-DS20001733L.pdf)
- For the LM358 family TI adds: do not tie inputs, used or unused, directly to ground or another low-impedance node; 1 to 10 kohm in series is acceptable in most cases. — [SLOA277B 7](https://www.ti.com/lit/an/sloa277b/sloa277b.pdf). SBOA204A does show a direct ground connection for a different split-supply part, so this rule is specific to the family.
- **Decoupling, MCP600x**: 0.01 to 0.1 uF within 2 mm of the supply pin and 1 uF or more within 100 mm. — [MCP600x DS 4.4](https://ww1.microchip.com/downloads/en/DeviceDoc/MCP6001-1R-1U-2-4-1-MHz-Low-Power-Op-Amp-DS20001733L.pdf)
- **Decoupling, LM358**: a low-ESR 0.1 uF ceramic from each supply pin to ground, as close as possible; one is enough with a single supply. — [LM358 DS 8.3 and 8.4](https://www.ti.com/lit/ds/symlink/lm358.pdf)
- **Capacitive load, MCP600x**: above 100 pF at G = +1, add a small series resistor; confirm by bench evaluation and simulation. — [MCP600x DS 4.3](https://ww1.microchip.com/downloads/en/DeviceDoc/MCP6001-1R-1U-2-4-1-MHz-Low-Power-Op-Amp-DS20001733L.pdf)
- **Crossover, LM358**: a pull-up or pull-down resistor that keeps one driver active removes the delay. — [SLOA277B 4.3](https://www.ti.com/lit/an/sloa277b/sloa277b.pdf)

### Inferences

| Check | Needs | Type |
|---|---|---|
| Supply outside range or above absolute maximum | per-part limits | simulation result |
| Op-amp input floating | netlist | ERC |
| Package with unassigned amplifiers | notion of package (dual, quad) | ERC, PCB phase |
| No capacitor between supply pin and ground | netlist | ERC; distance only in the PCB phase |
| More than 100 pF directly at the output | netlist | ERC warning |
| Input outside common-mode range during the run | per-part limits | simulation result |
| Output saturated or current-limited | per-part limits | simulation result |

- With ideal supplies a missing decoupling capacitor has no visible effect in simulation, so only a rule can catch it.
- The component is a single amplifier, while an MCP6002 or LM358 package holds two. The PCB phase needs that mapping.

### Gaps
- Whether the project's current ERC already covers floating op-amp inputs was not checked.
