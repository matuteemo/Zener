# Baseline: earlier claims to validate

Written by the coordinator. Nothing here is externally verified unless a source is named. "Measured" means simulated with the shipped models in the ngspice worker (release build, batch mode), never on physical parts. Scripts: `go.py`, `go2.py`, `sem.cir` in this folder. In `go.py` the astable breakdown diode is reversed, so its breakdown=1 rows are invalid; `go2.py` corrects them.

Project facts to read: `docs/Proposal.md` (phases in section 8), `assets/library/*.json` (models), `openspec/specs/library/spec.md`, `openspec/specs/sim/spec.md`, `openspec/changes/archive/2026-12-23-complete-base-library/design.md`, `tests/real_components/`.

## Claims

| Id | Claim | Basis |
|---|---|---|
| C1 | Diode at 10 mA: model 0.729 V; data sheet max 1 V | measured + Vishay 1N4148 |
| C2 | NPN gain at 0.1/1/10/50/100 mA, VCE 1 V: 201/198/175/115/81; 2N3904 minimums 40/70/100/60/30, maximum 300 at 10 mA | measured + onsemi. Loss of gain at low current is not modeled |
| C3 | NPN VCE(sat) 0.087 V at 10 mA/1 mA (max 0.2); VBE(sat) 0.743 V (0.65 to 0.85) | measured + onsemi |
| C4 | NMOS RDS(on): 1.50 ohm at 10 V/0.5 A (max 5); 2.67 ohm at 4.5 V/75 mA (max 6) | measured + onsemi 2N7000 |
| C5 | PMOS RDS(on) 3.59 ohm at 10 V/0.2 A (BS250 typical 3.5, max 5) | measured + BS250 sheet |
| C6 | MOSFET has no drain breakdown: 100 mH/100 ohm coil at 12 V switched off without diode peaks at 16 480 V; with an added 60 V breakdown, 60.2 V | measured. "A real one avalanches from about 60 V and may be damaged" is unverified |
| C7 | BJT has no collector-emitter breakdown: blocks 100 V; 2N3904 guarantees 40 V | measured + onsemi |
| C8 | BJT has no base-emitter breakdown: astable (47k, 1 uF) 15.0 Hz at 12 V, 20.7 Hz with an assumed 7 V breakdown; at 9 V 14.9 and 16.5 Hz; at 5 V no change. Guaranteed minimum is 6 V | measured, the 7 V is an assumption |
| C9 | Op-amp, 5 V single supply, follower with 4.8 V in and 1 kohm load: model gives 4.55 V; LM358 guarantees only about 3.5 V | measured + TI LM358, swing condition needs checking |
| C10 | Op-amp shorted at 5 V: model 50 mA; MCP6002 23 mA typical at 5.5 V | measured + Microchip |
| C11 | Op-amp has no quiescent current; LM358 0.35 mA per channel typical, MCP6002 0.1 mA | model + data sheets |
| C12 | One LED only (IS=1e-20 N=2 RS=2): 2.22 V at 20 mA. 3.3 V with 100 ohm: 11.3 mA; fits of 1.9 V and 3.2 V give 14.3 and 2.7 mA. No reverse breakdown | measured + search summary only (red about 1.85 V, green InGaN about 3.2 V, 5 V maximum reverse) |
| C13 | 2N7000 threshold 0.8 to 3.0 V. With 3.3 V gate, 12 V and 60 ohm: 191/180/13 mA for 0.8/2.1/3.0 V | measured + onsemi |
| C14 | 20 us maximum step (Gear) damps LC ringing: 1 mH, 1 ohm, amplitude after 1 ms, theory 0.607: 0.606 at 1 kHz, 0.591 at 2 kHz, 0.522 at 3 kHz, 0.322 at 5 kHz, 0.186 at 10 kHz. A 1 us step gives 0.605 or 0.606 | measured + theory |
| C15 | No component computes power or warns about absolute maximum ratings | reading of code and models |
| C16 | Capacitor has leakage but no ESR; inductor has series resistance but no saturation or parallel capacitance; no temperature or tolerance anywhere | reading of models |
| C17 | Existing tests mostly compare the model with its own equation, not with the part | reading of tests |
| C18 | Op-amp defaults mix two parts (MCP6002 and LM358) | design.md |
| C19 | PMOS charges: model gate-source 20 pF + gate-drain 5 pF; BS250 typical Ciss 60 pF. No drain-body capacitance in either MOSFET | reading of models + BS250 |

## Earlier recommendations to test, not to assume

1. Physical limits (breakdowns, op-amp output and supply current). 2. Overload warnings. 3. Step adapted to the circuit. 4. Tests against data sheets. 5. Semiconductors and op-amp as named real parts; passives generic. The developer has not decided on 5.
