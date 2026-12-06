---
id: TASK-004
title: "Validate transient accuracy on RC step charge and half-wave diode-LED rectifier"
phase: mvp
sprint: sprint-01-spice-spike
module: sim
owner: claude
auditor: antigravity
status: todo
updated: 2026-12-05
signed_by: "@claude"
depends_on: ["TASK-003"]
openspec: null
created: 2026-12-05
---

# TASK-004 — Validate transient accuracy on RC step charge and half-wave diode-LED rectifier

## Goal
Extract time-series transient vectors from `libngspice`'s `SendData` callback and validate numerical accuracy against analytical expectations on two MVP analog reference circuits.

## Scope
* **In scope:**
  * `SendData` callback capture of time and node-voltage / branch-current vectors during `.tran` inside the worker engine.
  * `tests/reference_circuits/rc_step_charge.cir` ($V_0 = 5\,\text{V}, R = 1\,\text{k}\Omega, C = 1\,\mu\text{F}, \tau = 1\,\text{ms}$).
  * `tests/reference_circuits/half_wave_led_rectifier.cir` (sinusoidal source, current-limiting resistor, diode/LED model, load resistor).
  * Automated numerical regression tests comparing simulated waveforms against analytical bounds.
* **Out of scope:**
  * Phase 2 batch `.dc` / `.ac` sweeps, Bode plots, FFT spectrum analysis, and XSPICE digital circuits.

## Target Files
* `tests/reference_circuits/rc_step_charge.cir`
* `tests/reference_circuits/half_wave_led_rectifier.cir`
* `modules/sim/src/worker/SpiceWorkerEngine.cpp`
* `modules/sim/tests/TransientReferenceCircuitTests.cpp`

## Test First
Write numerical regression tests before implementing `SendData` vector extraction (`AGENTS.md` §4):
* Test file: `modules/sim/tests/TransientReferenceCircuitTests.cpp` (`gtest`).
* Assertions:
  1. **RC step charge:** source `PULSE(0 5 0 1u 1u 10 20)`, `.tran 10u 5m 0 10u`. $V_C$, linearly interpolated at $t = 1, 2, 5\,\text{ms}$, matches $3.1606$, $4.3233$, $4.9663\,\text{V}$ within $1\%$.
  2. **Half-wave rectifier:** `SIN(0 5 50)`, $220\,\Omega$ series resistor, `.model DLED D(IS=1e-20 N=2 RS=2)`, $1\,\text{k}\Omega$ load, `.tran 20u 40m 0 20u`, 27 °C. At $t = 5\,\text{ms}$: $V_{\text{load}} = 2.3976\,\text{V}$ within $1\%$. At $t = 15\,\text{ms}$: $|I| \le 1\,\mu\text{A}$ and $|V_{\text{load}}| \le 1\,\text{mV}$.
* Verification command: `cmake --build --preset headless && ctest --preset headless -R TransientReferenceCircuitTests --output-on-failure`

## Acceptance Criteria
* [ ] Both reference circuits live under `tests/reference_circuits/` and run via isolated `zener-spice-worker`
* [ ] RC step response and half-wave rectifier assertions pass within documented tolerances
* [ ] Runs deterministically and cleanly under `headless` and `asan` presets

## Audit Checklist
* [ ] Aligns with `docs/Proposal.md` §6 (`Reference circuits`) and Phase 1 analog MVP scope (§8)
* [ ] Physical values remain `double` (`AGENTS.md` §3.9)
* [ ] Tests were not relaxed or altered to pass (`AGENTS.md` §4)
* [ ] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-05 | todo | @antigravity — Drafted for Sprint 01 (pending @developer approval)
* 2026-12-05 | todo | @claude — Revised after developer-approved audit: fixed models and tolerances
