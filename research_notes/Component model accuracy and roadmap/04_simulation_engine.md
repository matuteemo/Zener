# Numerical accuracy of the transient simulation and ngspice facilities for design verification

Conventions. **[M]** = my own measurement, 2026-12-24, on the project build of ngspice, i5-12450H; simulated, never measured on physical parts. **[S]** = read in the ngspice 45.2 source that the build uses (`~/vcpkg/buildtrees/ngspice/src/-a36329c1df.clean/src/`, abbreviated `src/`). **[D]** = my derivation. Everything else is a document that I opened.

Versions. The project port builds **ngspice 45.2** with `--disable-xspice --disable-osdi`, KLU present ([S]: `ports/ngspice/portfile.cmake`, generated `config.h`). The official manual online is **version 47+ (development, 15 November 2026)**: [PDF](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf). Sections and pages below refer to it; `#page=N` opens the page. Where manual 47+ and source 45.2 differ, this is stated.

## 1. Claim C14: does the 20 us step with Gear damp LC ringing, and why?

### Takeaway
**C14: confirmed as an effect; the wording "20 us maximum step" is only part of the cause.** Up to about 3 kHz the 20 us limit sets the step. From about 5 kHz ngspice already shortens the step by itself, but its default error control stops at about 13 steps per period, where Gear 2 still destroys the ringing. So the cause is Gear 2 plus loose error control plus the 20 us limit.

### Cited Findings
- Kundert and Clifford (Cadence): "Artificial numerical damping is an artifact of Gear and backward-Euler, switch to trapezoidal to avoid it"; "Point-to-point ringing is an artifact of the trapezoidal rule, switch to Gear to avoid it" — [Achieving Accurate Results With a Circuit Simulator, slides 21-22](https://forum.qorvo.com/uploads/short-url/1TN852pxS4sfA1zyEOFwruEtIII.pdf)
- An LC resonator "also stores error without loss", so small errors accumulate at each step — [same, slide 38](https://forum.qorvo.com/uploads/short-url/1TN852pxS4sfA1zyEOFwruEtIII.pdf)
- Nagel: the trapezoidal solution alternates around the right one when |h*lambda| > 2; "harmless if the LTE is maintained at a satisfactory level" — [Nagel, SPICE2, ERL-M520, 1975, section 6.10, PDF p. 191](https://www2.eecs.berkeley.edu/Pubs/TechRpts/1975/ERL-m-520.pdf). With iteration-count step control neither Gear 2 nor trapezoidal is always acceptable (PDF p. 213).
- Trapezoidal "does not exhibit artificial numerical damping"; Gear 2 is free of ringing but adds damping, which lowers the computed Q of an oscillator — [Spectre RF theory, mirror, citing Kundert 1995](https://wyz569.github.io/virtuoso/doc/spectreRFTheory/chap3.html)
- ngspice: a small reduction of `XMU` such as 0.495 "may already suppress trap ringing", but can wrongly make a circuit look stable — [manual 11.1.4, p. 326](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=326)

### Derivation [D]
For a pure oscillation, theta = 2*pi/n, n = steps per period, fixed step. Gear 2 = BDF2, `(3/2 - 2/z + 1/(2 z^2)) = i*theta`.

| Method | Amplitude factor per cycle (large n) | Frequency error |
| :--- | :--- | :--- |
| Gear 2 | exp(-(pi/2)*theta^3) = exp(-390/n^3) | -13.2/n^2 |
| Backward Euler | exp(-pi*theta) = exp(-19.7/n) | -13.2/n^2 |
| Trapezoidal | 1 (no damping) | -3.3/n^2 |
| Trapezoidal with `xmu` | exp(-19.7*(1-2*xmu)/n) | -3.3/n^2 |

Exact roots, amplitude kept per cycle:

| n | Gear 2 | Backward Euler | Trap | xmu 0.49 | xmu 0.495 | Gear 2 frequency error |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 5 | 0.560 | 0.094 | 1 | 0.945 | 0.972 | -23 % |
| 10 | 0.822 | 0.189 | 1 | 0.965 | 0.982 | -9.3 % |
| 20 | 0.962 | 0.390 | 1 | 0.981 | 0.990 | -2.9 % |
| 25 | 0.979 | 0.465 | 1 | 0.985 | 0.992 | -2.0 % |
| 50 | 0.997 | 0.676 | 1 | 0.992 | 0.996 | -0.5 % |
| 100 | 0.9996 | 0.821 | 1 | 0.996 | 0.998 | -0.13 % |

Equivalent numerical quality factor of Gear 2: Q_num = n^3/124 (n=13: 18; n=50: 1000; n=100: 8000). To keep Q_num at least 10 times the Q of the circuit: n >= (1240*Q)^(1/3), so 23 for Q=10, 40 for Q=50, 50 for Q=100.

### Measurement [M]
Same circuit as C14 (1 mH, 1 ohm, amplitude after 1 ms, exact 0.607), amplitude from stored energy. "Predicted" applies the fixed-step formula to the steps that ngspice really took.

| Frequency | C14 value | Mine, 20 us | Predicted | Steps per period really used | Longest step |
| :--- | ---: | ---: | ---: | ---: | ---: |
| 1 kHz | 0.606 | 0.607 | 0.605 | 59 | 20 us |
| 2 kHz | 0.591 | 0.593 | 0.582 | 30 | 20 us |
| 3 kHz | 0.522 | 0.530 | 0.508 | 20 | 20 us |
| 5 kHz | 0.322 | 0.363 | 0.324 | 14 | 19 us |
| 10 kHz | 0.186 | 0.187 | 0.165 | 13 | 9.9 us |
| 20 kHz | not in C14 | 0.049 | 0.042 | 12 | 5.0 us |

- With a 1 us step: 0.605 to 0.607 up to 10 kHz, but 0.575 at 20 kHz (50 steps per period).
- The formula explains the figures within 0.04. The small difference with C14 at 5 kHz comes from how the amplitude is read (peak against energy).

### Does the truncation error control prevent it? No, with the defaults
- Defaults in 45.2: `trtol`=7, `reltol`=1e-3, `chgtol`=1e-14 C, `abstol`=1e-12 A, `vntol`=1e-6 V, `gmin`=1e-12 S [S: `spicelib/analysis/cktntask.c`]; same in [manual 11.1.2 and 11.1.4, p. 323-326](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=323).
- The step is limited by `sqrt(trtol*tol/(factor*DD))`, with tol the larger of a current term and a charge term, factor 2/9 for Gear 2 and 1/12 for trapezoidal [S: `spicelib/analysis/cktterr.c`]. For a sinusoid this gives about 14 steps per period for Gear 2 at the defaults, about 9 for trapezoidal, 38 with `trtol=1` and 5 with `reltol=1e-2` [D]. The measurement agrees: 13, 8, 31 and 6.
- It controls the error of each step, not the accumulated one; Kundert, slide 23: global error is hard to estimate, so the local one is used.
- `chgtol`=1e-18 changed nothing in this circuit [M].

Amplitude after 1 ms, 20 us limit, exact 0.607 [M]. In brackets, steps per period:

| Options | 1 kHz | 3 kHz | 10 kHz | 20 kHz |
| :--- | ---: | ---: | ---: | ---: |
| gear (today) | 0.607 (60) | 0.530 (20) | 0.187 (13) | 0.049 (12) |
| gear `reltol=1e-2` (today's real-time mode) | 0.607 | 0.530 | **0.003** (6) | **0.000** (3) |
| gear `trtol=1` | 0.607 | 0.591 (33) | 0.539 (31) | 0.471 (30) |
| gear `reltol=1e-4` | 0.607 | 0.596 (37) | 0.557 (35) | 0.505 (35) |
| gear `trtol=1 reltol=1e-4` | 0.607 (78) | 0.605 (72) | 0.599 (71) | 0.589 (71) |
| gear `reltol=1e-5` | 0.606 (86) | 0.606 (82) | 0.601 (80) | 0.594 (80) |
| trap | 0.606 | 0.613 (20) | 0.648 (8) | 0.650 (8) |
| trap `trtol=1` | 0.606 | 0.611 (23) | 0.612 (20) | 0.613 (20) |
| trap `reltol=1e-4 xmu=0.495` | 0.604 | 0.595 (26) | 0.561 (24) | 0.515 (24) |
| trap `reltol=1e-4 xmu=0.499` | 0.606 | 0.607 (26) | 0.600 (24) | 0.590 (24) |

False oscillation in the astable of the design document, 2 s, direction changes above 1 mV at a collector [M]: gear 123, trap 72 678, `xmu=0.49` 677, `xmu=0.495` 1013, `xmu=0.499` 12 211, `xmu=0.499 reltol=1e-4` 123 (collector) and 171 (base).

### Inferences
- Decision D3 (Gear) was right about ringing, but its accuracy checks (159 Hz and 1 kHz, 50 or more steps per period) sit where Gear does not damp. They could not reveal C14.
- Cheapest correction: keep Gear and tighten the tolerances. `reltol=1e-4 trtol=1` keeps the error of this test below 3 % up to 20 kHz and costs only 6 % more points in the astable (109 061 against 103 296).
- Trap with `xmu=0.499 reltol=1e-4` gives similar accuracy with a third of the points in resonances, but with a loose `reltol` its ringing returns. Riskier; it needs a wider set of circuits.
- `trtol=1` contradicts one source: Kundert advises never below 2 and to tighten `reltol` instead (slide 28), because the step then follows Newton residues. ngspice itself uses 1 when XSPICE 'A' devices exist ([p. 326](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=326)). `reltol=1e-5` with the default `trtol` gives the same result without that objection.

### Gaps
- Kundert's 1995 book was not available; only his slides and a document that cites it.
- The Analog Devices article "SPICE Differentiation" did not open (time-out), so it is not used.
- Only linear LC and one astable were tested, in batch mode.

## 2. Choosing the maximum step without losing interactive speed

### Takeaway
Published rules go from 10 to 25 steps per period, but they assume trapezoidal integration; with Gear 2 about 35 are needed for 1 % loss per cycle and 50 for 0.3 %. Tolerances should do most of the work, with a circuit-derived step limit as a second barrier.

### Cited Findings
- "If simulating an oscillator, set TMAX for 10-25 time steps per period" — [Kundert and Clifford, slide 31](https://forum.qorvo.com/uploads/short-url/1TN852pxS4sfA1zyEOFwruEtIII.pdf)
- TMAX "should not normally be used to control error": it only shrinks large steps and does not tighten Newton convergence; tighten RELTOL. Exception: signals that are very small against their DC level, such as an oscillator that starts — [same, slide 28](https://forum.qorvo.com/uploads/short-url/1TN852pxS4sfA1zyEOFwruEtIII.pdf)
- TMAX "should not exceed one tenth the period of the highest frequency signal" — [NI Multisim, TMAX Setting Guidelines](https://www.ni.com/docs/en-US/bundle/multisim/page/topics/tmax-setting-guidelines.html)
- Without `tmax`, ngspice uses the smaller of `tstep` and (tstop-tstart)/50 — [manual 11.3.10, p. 338](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=338)
- The shared library calls `GetSyncData` before each step; the caller may set its own, smaller step — [manual 15.6.1, p. 524](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=524)

### Measured cost [M]
Batch, including the CSV output, so only an estimate for live runs.

| Circuit | Limit | Points per simulated second | Speed against real time |
| :--- | ---: | ---: | ---: |
| Astable, 2 BJT | 20 us | 52 000 | 7.8x |
| | 5 us | 202 000 | 2.3x |
| | 2 us | 501 000 | 1.0x |
| | 1 us | 1 001 000 | 0.5x |
| RLC driven at 10 kHz | 20 us, gear | 127 000 | 3.8x |
| | 20 us, gear `trtol=1` | 304 000 | 1.6x |
| | 1 us | 1 000 000 | 0.7x |

This machine accepts 300 000 to 680 000 steps per second in tiny circuits.

### Inferences
- A fixed 1 us step is not viable in real time. Tolerances spend steps only where the signal moves: the astable needs 2 % more points with `trtol=1`, against 20 times more with a 1 us limit.
- Step limit rule for the netlist compiler: `h_max = min(20 us, 1/(N*f_max))`, N = 50, f_max = the highest among
  1. the frequency of each sine or pulse source, known exactly;
  2. 1/(2*pi*sqrt(L*C)) for each inductor with the capacitors of its nets, a cheap upper estimate. Parasitic picofarads must be ignored or they force nanosecond steps.
- `h_max` needs a floor, about 2 to 5 us, to keep real time. Below it the interface should say that ringing above about 1/(50*floor), 4 to 10 kHz, is not reliable at full speed, or run in slow motion.
- The compiler already takes `maximumStep`, and `onLiveStep` already imposes smaller steps through `GetSyncData`; no new mechanism is needed.
- A cheap runtime check: repeat a run with half the step or a tenth of `reltol` and compare. It is the only general proof of convergence.

### Gaps
- No source found that derives a step from the circuit automatically for an interactive simulator; the rule above is mine.
- Live mode not timed. Changing `reltol` or `trtol` during a run without halting was not tested.

## 3. ngspice facilities for realistic verification

### Takeaway
SOA checks, device power and temperature work in the continuous transient with the present build. Three obstacles: **the MOSFETs of the library (LEVEL=1) have no SOA check at all**, **the worker discards SOA messages**, and vendor models that use `VSWITCH` or `TABLE` fail without XSPICE.

### Summary
"Live" = works in one continuous transient through the shared library. "Repeated runs" = needs an analysis that ends, so a second worker or batch run.

| Facility | Exact syntax | Manual | Live? | Cost |
| :--- | :--- | :--- | :--- | :--- |
| SOA checks | `.options warn=1 maxwarns=N` plus `*_max` in `.model` | [11.5, p. 349](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=349) | Yes [M] | About 1 to 6 % [M] |
| Device power | `.save @q1[p]` | [27.1, p. 687](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=687) | Yes, one value per step [M] | One channel per device |
| All currents | `.options savecurrents` | [11.7.3, p. 361](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=361) | Not tested | 1 to 4 vectors per device; may lag one step |
| `.probe p(XU1)` | subcircuit power | [11.6.5.3, p. 359](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=359) | Not tested | Extra vectors |
| Ambient temperature | `.temp 40`, `.options temp=60` | [1.3.2, p. 44](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=44) | Yes, but fixed during the run | None |
| Device temperature | instance `temp=`, `dtemp=`; `tc1`, `tc2` | [1.3, p. 42-44](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=43) | Yes, fixed | None |
| Self-heating | `thermal` flag and thermal pins | VDMOS [7.7, p. 177](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=177); diode [7.2.2, p. 142](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=142) | Yes: temperature is a node [M] | 1 or 2 extra nodes |
| Monte Carlo | `agauss()` in the netlist, or `alter`/`altermod` in a loop | [18.5, p. 555](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=555) | Repeated runs [M] | N runs |
| Worst case | `alterparam x=v` then `reset` | [13.5.5, p. 403](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=403) | Repeated runs | 2^k corners |
| `.meas` | `meas tran m1 max v(b)` | [11.4, p. 342](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=342) | After the run ends | Keeps the vectors |
| Noise | `.noise v(out) V1 dec 10 1 1meg` | [11.3.4, p. 332](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=332) | Separate analysis | Low; not with KLU |
| Sensitivity | `.sens v(out)` (DC or AC) | [11.3.7, p. 335](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=335) | Separate analysis | Low |
| KLU | `.options klu` | [11.1.1, p. 322](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=322) | Not tested live; batch transient works [M] | 20 to 30 % **slower** in the astable [M] |
| XSPICE | configure `--enable-xspice` | [Ch. 8, p. 179](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=179) | Absent from this build | Rebuild, code model files |
| Voltage-based error control | `option newtrunc` | [12.12, p. 383](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=383) | Not in 45.2; added in [release 46](https://ngspice.sourceforge.io/news.html) | "Largely unexplored" |

The worker accepts only `.op` and `.tran` today, so noise, sensitivity, `meas` and loops need a worker change.

### SOA parameters: which exist for which device
From manual 11.5, contrasted with source 45.2:

| Device | Parameters | Note |
| :--- | :--- | :--- |
| Resistor, capacitor | `bv_max` | Voltage only. No power limit |
| Inductor, sources, switch | none | [S] no check function |
| Diode | `bv_max`, `fv_max`, `id_max`, `pd_max`, `te_max` | Derating with `rth0`, `tnom` |
| BJT, levels 1 and 2 | `vbe_max`, `vbc_max`, `vce_max`, `vcs_max`, `ic_max`, `ib_max`, `pd_max` | `te_max` is accepted but "not (yet) used"; no self-heating |
| **MOS level 1** (also 2, 3, 6, 9) | **none** | [S] `mos1init.c`: `DEVsoaCheck = NULL`. [M] `vds_max` gives "unrecognized parameter ... ignored" |
| BSIM3, BSIM4, HiSIM | `vgs_max`, `vgd_max`, `vgb_max`, `vds_max`, `vbs_max`, `vbd_max` | Manual 11.5.4 says only "MOS" |
| VDMOS | `vgs_max`, `vgd_max`, `vds_max`, `vgsr_max`, `vgdr_max` **and** `id_max`, `idr_max`, `pd_max`, `te_max`, `derating` | The manual omits the second group; the 45.2 source has it and [M] `id_max` and `pd_max` warn |

`Bv_max`, `Id_max`, `Ic_max`, `Vce_max` and `Pd_max` therefore exist, but none for the MOSFET model in use.

### Limits of the SOA check
- It runs at each accepted time point [S: `dctran.c`] and compares **instantaneous** values. It has no notion of pulse duration or average power.
- Message: `Instance: q1 Model: qn Time: 0.00169 |Vce|=40.7001 has exceeded Vce_max=40` [M]. It is free text on **stdout**, which `onOutput` in `SpiceWorkerEngine.cpp` ignores (it forwards only `stderr`). `warn=1` alone would show nothing.
- `maxwarns` (default 5) counts per kind of check and **family of devices**, not per instance: the counters are static variables, reset when the analysis starts [S: `bjtsoachk.c`, `vdmossoachk.c`]. In a run that never ends, one transistor can silence all the others.
- A diode without `RS` reports `Pd=inf` and warns falsely; with `RS=1` it is correct [M].
- With `rth0` and `tnom`, the BJT message prints the wrong variable (`pow` instead of `pd`), so its power figure is meaningless; the comparison itself is right [S: `bjtsoachk.c`; not run].

### Temperature and self-heating
- Default 27 C. Temperatures "are static throughout the simulation" ([p. 44](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=44)). A live temperature control needs a restart or a thermal node.
- `tc1`, `tc2` and `dtemp` verified on a divider at 77 C with `dtemp=50`: the result matches the formula [M].
- Self-heating exists for VDMOS, diode, VBIC and HICUM; not for the Gummel-Poon BJT or MOS level 1 (manual 7.2.2, 7.7, 11.5.3.1).
- The thermal circuit starts settled at the operating point: my VDMOS started already at 311 C [M].

### VDMOS against LEVEL=1
- VDMOS has body diode, breakdown (`BV`, `IBV`, `NBV`), nonlinear gate-drain capacitance, subthreshold conduction, temperature coefficients and thermal pins — [manual 7.7, p. 172-178](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=172)
- Coil of C6 (100 mH, 100 ohm, 12 V, no diode): VDMOS without `BV` peaks at 12 929 V, with `BV=60` at **60.5 V**, and `@m1[p]` reports 8.5 W at the peak [M].

### Vendor models
- `ngbehavior` flags: `ps`, `lt`, `ltps`, `ki`, `hs`, `spe`, `eg`, `s3`; suffix `a` converts the whole netlist, otherwise only `.include` files — [manual 12.11, p. 376-382](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=376). LTspice support is "only a subset". The worker sends the netlist in memory, so it needs the `a` form or a real `.include`.
- `ngSpice_Command("set ngbehavior=psa")` before `ngSpice_Circ` works [M].

| Syntax, this build without XSPICE [M] | No mode | `psa` |
| :--- | :--- | :--- |
| `E ... VALUE={LIMIT(V(a),0,3)}`, 5 V in | **0 V, no error** | 3 V, correct |
| `D1 a e DM 2` (area) | Fails | Correct |
| `E ... TABLE {...}` | Fails | Fails |
| `VSWITCH` switch | Fails | Fails: becomes an XSPICE device |

The first row is dangerous: a vendor model loaded without the mode can give a wrong result in silence.

### What the engine setup needs, in order
1. **Tolerances**: Gear with `reltol=1e-4 trtol=1`, or `reltol=1e-5`. Accept with the LC test at 3, 10 and 20 kHz.
2. **Real-time mode**: stop using `reltol=1e-2` (section 4).
3. **Step from the circuit** (section 2).
4. **MOSFETs to VDMOS**: solves C6, gives SOA, body diode and thermal pins. Refit the parameters against the data sheets.
5. **Overload warnings from streamed values**: stream `@dev[p]`, voltages and currents and compare them in project code, which allows averages, pulse duration and one state per component. ngspice SOA is a useful second check in batch tests.
6. **Tolerances and worst case** as repeated batch runs in separate workers.
7. **XSPICE**: only when importing vendor models becomes a goal.

### Gaps
- `.probe`, `savecurrents`, `bg_halt` + `alter` + `bg_resume`, and diode self-heating were not run.
- No test with real vendor files.

## 4. Tolerances in microampere and millivolt circuits, and `reltol=1e-2`

### Takeaway
The absolute defaults (1 pA, 1 uV) suit microampere and millivolt circuits. `gmin` matters only at nanoamperes. The harm of `reltol=1e-2` is not in slow circuits but in resonances, where it removes the error control.

### Cited Findings
- `ABSTOL` 1 pA, `VNTOL` 1 uV, `GMIN` 1e-12, `RELTOL` 0.001 — [manual 11.1.2, p. 323-324](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf#page=323)
- Newton accepts a node when its change is below `reltol*max(|old|,|new|) + vntol`; for currents, with `abstol` [S: `maths/ni/niconv.c`].
- "All Newton convergence tolerances are also used as truncation error tolerances" — [Kundert and Clifford, slide 28](https://forum.qorvo.com/uploads/short-url/1TN852pxS4sfA1zyEOFwruEtIII.pdf)
- `CHGTOL` should be about VNTOL x the smallest interesting capacitance; otherwise SPICE ignores large voltage errors on small capacitors — [same, slides 26 and 28](https://forum.qorvo.com/uploads/short-url/1TN852pxS4sfA1zyEOFwruEtIII.pdf)
- `GMIN` can cause droop in sample-and-hold circuits — [same, slide 37](https://forum.qorvo.com/uploads/short-url/1TN852pxS4sfA1zyEOFwruEtIII.pdf)

### Measurements [M]
- Diode at 0.48 uA (10 Mohm): identical with `reltol` 1e-3 or 1e-2 and `abstol` 1e-12 or 1e-9.
- Reverse diode in series with 1 Gohm: 2.475 V with the default `gmin`, 0.827 V with `gmin=1e-9`. Never raise `gmin` to help convergence without saying so.
- Common-emitter amplifier, 1 mV input at 1 kHz: 302.4 mV peak to peak with 1e-3, 302.7 mV with 1e-2 (20 us).
- RC filter, 5 mV at 1 kHz: 3.521 and 3.519 mV; theory 3.536.
- **Resonance at 10 kHz: 0.187 with 1e-3 and 0.003 with 1e-2; exact 0.607.**
- `reltol=1e-2` did not reduce the time of the astable: 0.28 s against 0.26 s; points fell by 1 %.

### Inferences
- `reltol` relates to the total voltage of the node. A 1 mV signal over 5 V has a tolerance of 5 mV with 1e-3 and 50 mV with 1e-2. Newton usually ends far better than its limit, which is why the amplifier was correct, but nothing guarantees it.
- `chgtol`=1e-14 C equals 10 pF x 1 mV: below that charge the error control relaxes and only the maximum step protects.
- The real-time mode combines `reltol=1e-2` with steps of up to 100 us. At 100 us a 1 kHz resonance has 10 steps per period and loses 18 % per cycle with Gear [D]. The spec test with the RC ladder cannot detect it, because a ladder does not resonate.

### Gaps
- `reltol=1e-2` may speed up large nonlinear circuits; only the astable was timed.

## 5. How should simulator results be validated?

### Takeaway
Sources separate two questions: does the simulator solve its equations (reference circuits, regression suites), and does the model behave like the part (comparison with measurements in circuits like the real use). C17 describes tests that answer only the first.

### Cited Findings
- To validate a model, it "is tested for a variety of circuit conditions that are similar to those that may be encountered by different applications"; models from simulator libraries are compared with measurements on a test bench. A NIST/IEEE Working Group on Model Validation was created for this — [Berning and Hefner, IEEE Trans. Industry Applications 37(2), 2001](https://tsapps.nist.gov/publication/get_pdf.cfm?pub_id=18838)
- Manufacturer models may not reproduce the devices at hand, partly because of limited equations and inaccurate measurement data, and do not reproduce variation between devices — [Matsumoto et al., IFEEC 2025](https://www-vlsi.es.kit.ac.jp/thesis/papers/pdfs/IFEEC2025_kmatsumoto.pdf) (SiC MOSFETs)
- Xyce keeps "over 2000 tests", some to prevent fixed bugs from returning — [Sandia, Running the Xyce Regression Suite](https://xyce.sandia.gov/documentation/RunningTheTests.html)
- ngspice offers `make check`, Valgrind runs over many netlists, ISCAS85 circuits and test circuits for KiCad with expected plots — [ngspice, Tests and Quality Assurance](https://ngspice.sourceforge.io/quality.html). The page mentions no comparison with physical measurements.
- Checklist for accuracy problems: operating point, topology, models, values, supplies, stimuli, then tighten RELTOL and check GMIN — [Kundert and Clifford, slide 31](https://forum.qorvo.com/uploads/short-url/1TN852pxS4sfA1zyEOFwruEtIII.pdf)

### Inferences: four levels of tests
1. **Numerical**: circuits with exact solution. Add an LC that rings at 3, 10 and 20 kHz with an amplitude and frequency limit; I found none in `tests/` or `modules/*/tests` (only the absence of false oscillation after switching a coil off is tested).
2. **Convergence**: same circuit with a tenth of `reltol`; the result must not change beyond a limit.
3. **Model against data sheet**: each test repeats the conditions of one row of the sheet and checks minimum and maximum, not only typical.
4. **Model against measurement**: a few built circuits (astable, coil switch-off, amplifier) measured with an oscilloscope. Only this level supports the claim "it behaves like the real one".

### Gaps
- No standard set of low-cost discrete circuits with published measurements was found.
- The procedures of the NIST/IEEE group were not located, only the reference to them.
