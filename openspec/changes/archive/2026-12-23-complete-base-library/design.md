# Design

## Context

See `proposal.md` for the motivation. A component is a JSON descriptor whose SPICE lines are filled in by the netlist compiler, so most of the electrical work needs no C++. Three things do:

* The only live input today is a switch, open or closed.
* The canvas knows each symbol by its identifier, has a copy of its pins and draws each lead towards the center, which only works for two aligned pins.
* The transient uses steps of up to 20 us, and the graph keeps one point every 10 ms.

All figures below come from a throwaway prototype that ran the proposed models in the current `release` worker, in batch mode. The tests of this change must reproduce them in live mode.

## Goals / Non-Goals

**Goals:** circuits that behave like the real ones at the frequencies that a 20 us step can represent, and components defined only by data.

**Non-Goals:** exact match with a data sheet, thermal effects, and effects faster than 20 us.

## Decisions

### D1. Semiconductors: real by default, ideal by editing

Each part uses the standard SPICE equation, which is the one that students learn, plus the parameters of the real effects. Editing those parameters reaches the ideal behavior, so there is no separate ideal component.

| Component | Ideal behavior | Real effects | Origin of the defaults |
| :--- | :--- | :--- | :--- |
| Diode | Diode equation | Series resistance, breakdown, charge | At first a manufacturer model of the 1N4148; since 2026-12-24, our own fit to its data sheet |
| NPN, PNP | `Ic = gain * Ib` | Early effect, loss of gain at high current, charge | At first published 2N3904 and 2N3906 models; since 2026-12-24, our own fit to their data sheets |
| MOSFET | Square law | Drain resistance, channel length, body diode, gate charge | Fitted to the 2N7000 and BS250 data sheets |

* **Gain of the bipolar transistors.** The common 2N3904 model has a gain above 400 with a base leakage that lowers it. The University of Rhode Island course on this model shows that its results do not match hand calculations with a gain of 200. The gain is therefore the one that the user reads, and that leakage is left out. The loss of gain at very low currents is not modeled.
* **MOSFET fit.** The transconductance follows from `KP = gm^2 / (2 * Id)`: 320 mS at 200 mA gives 0.256 for the 2N7000, and 150 mS gives 0.056 for the BS250. The prototype has 1.50 Ohm and 3.59 Ohm at 10 V. The data sheets give 3.5 Ohm (typical) for the BS250 and, depending on the maker, 1.2 Ohm (typical) to 5 Ohm (maximum) for the 2N7000.
* **MOSFET type.** The source and the body are joined, so the body diode appears by itself.

Charges stay fixed in the model, as they act far below the 20 us step. Alternative: one component per part number. Rejected: it multiplies the files without adding behavior, and Phase 2 imports vendor models.

### D2. Play switches the power on

ngspice starts from the settled state, so a capacitor appears charged and a symmetrical oscillator stays balanced. The DC source becomes `PWL(0 0 1e-4 V)`. In the prototype, 10 kOhm and 100 uF reach 3.1603 V after 1 s (analytical: 3.1606 V).

Alternative: `uic` in the analysis line. Rejected: it skips the initial solution for the whole circuit, not only for the sources.

The op-amp also has the input offset voltage of a real part (2 mV). Without it, a relaxation oscillator with symmetrical supplies took about 0.5 s to start.

### D3. Gear integration

The trapezoidal method alternates around the real value after a sharp edge. Results of the prototype:

| Check | Trapezoidal | `xmu=0.49` | Gear |
| :--- | :--- | :--- | :--- |
| Direction changes above 1 mV, astable, 200 000 points | 167 023 | 175 | 15 |
| Voltage of a coil 30 ms after it is switched off (real: 0 V) | -447 V | 0 V | 0 V |
| Peak of a 159 Hz resonance after 14 cycles (analytical: 8.082 V) | 8.120 V | 8.067 V | 8.121 V |
| Amplitude of a 1 kHz sine in a filter (analytical: 0.8467 V) | 0.8460 V | 0.8455 V | 0.8448 V |

Gear removes the false oscillation and stays within 0.5 % in both accuracy checks. It is set by the netlist compiler, in one line for every circuit. The reference circuits of `sim` have their own netlists and do not change.

### D4. Operational amplifier

It is the classic macromodel with one dominant pole, reduced to what a student can observe. All stages are in the descriptor:

1. The input resistance and the offset voltage.
2. A transconductance stage with a limited current that charges a capacitor `C` of 1 nF. The small-signal slope is `2*pi*GBW*C`, and the limit is `slew_rate*C`, so bandwidth and slew rate are independent.
3. A resistor in parallel with `C` that sets the open-loop gain.
4. A clamp that stops the capacitor just beyond the supplies, so that the output leaves saturation without delay.
5. An output limited to the supplies, with its resistance.

| Check of the prototype | Measured | Theory |
| :--- | :--- | :--- |
| Gain 101, 100 kHz of bandwidth, sine of 100 Hz | 100.4 | 100.5 |
| The same with 990 Hz | 71.1 | 71.4 |
| The same with 3 kHz | 30.3 | 31.7 |
| Follower with 1 kHz of bandwidth, sine of 1 kHz | 0.7047 | 0.7071 |
| Slew rate of 0.5 V/us and of 5 V/ms | 0.489 V/us, 4.88 V/ms | 0.5, 5 |
| Second-order filter at its cutoff | 0.7069 | 0.7071 |

The defaults are 1 MHz, 0.5 V/us, a gain of 100 000 and 2 mV, near the MCP6002 and LM358 data sheets. As in the MCP6002, the output reaches both supplies.

A first version joined bandwidth and slew rate in one pole and was rejected: a follower of a 5 V square wave only reached 1.1 V.

Not modeled: supply current (the output current returns through ground), bias current, noise and common-mode limits.

### D5. Wiper as a separate input

The descriptor gets a `wiper` text next to `control`, and the command `set_wiper` a position. Alternative: one generic input for both. Rejected: it would change `set_switch`, which is in use, without removing any code.

* The external source starts at `dc 0`, as in the switch. With another value ngspice adds both.
* Each part of the track is `1 + R * fraction` Ohm, so neither reaches 0.
* The session keeps the positions as it keeps closed switches, sends all of them after a start, and forgets those of deleted components.
* The session checks the range, because the schema generator has no limits for numbers.

### D6. Symbols as a table

The canvas gets one entry per component: leads (pin and end at the body), body area, position of the reference and drawing function. It replaces the chains of `if` in `Symbols.cpp`. A test compares its pins with the shipped descriptors, so both copies cannot diverge.

Alternative: draw from the descriptor. Rejected for now: it needs a drawing format, which belongs with the symbol editor of Phase 2.

### D7. Push button

It has the model of the switch and uses `set_switch`. Only the canvas knows that it opens on release, by its identifier, as it does with symbols. It opens it also when the focus is lost or the gesture is cancelled, so that it cannot stay closed.

### D8. Reference text

`set_parameters` gets the optional fields `reference` and `reference_offset`, and a component keeps the offset. The dialog changes the name and the values with one command, so both are accepted or rejected together. The offset is in nanometers, relative to the component, and is not aligned to the grid. Without it, the text has its automatic place.

Alternative: one command for each field. Rejected: the dialog would need two commands for one edition.

`@developer` asked for this during the implementation and waived its tests, so no automatic test covers it.

## Risks / Trade-offs

* [The graph keeps one point every 10 ms, so a sine above about 10 Hz looks wrong in it, although it is simulated well] → The AC and pulse sources start at 1 Hz. The oscilloscope of a later sprint solves it.
* [An open switch in series with a coil gives almost 1 kV, as nothing absorbs its energy] → It is the expected lesson of the flyback diode. The simulation continues, and with a diode the peak is 0.8 V.
* [A gate that nothing discharges keeps a MOSFET on, as in reality] → No change. Its behavior is correct.
* [A step of 20 us gives few points per cycle above 1 kHz: the error of the gain is below 1 % up to 1 kHz and 4 % at 3 kHz] → Lower the bandwidth to study it. A shorter step is a decision for the oscilloscope sprint.
* [Transistor circuits were not measured in live mode] → The prototype simulated 5 s of the astable in 1.0 s in batch mode. The live tests check it again.
* [Extreme values can stop the solver] → The run ends in the failed state with its error, as today.

## References

* [1N4148 model, Nexperia](https://assets.nexperia.com/documents/spice-model/1N4148.txt), read through a search summary because the site rejects automatic downloads
* [Improved 2N3904 model, University of Rhode Island](https://www.ele.uri.edu/Courses/ele443/tutorials/q2n3904.model/)
* [2N7000 data sheet, onsemi](https://www.onsemi.com/download/data-sheet/pdf/2n7000-d.pdf) and [BS250 data sheet](https://hippo.feld.cvut.cz/katalog/pdf/BS250.PDF)
* [Op-amp macromodels, Texas Instruments SBOA027](https://edgeworker.ti.com/lit/pdf/sboa027) and [MCP6002 data sheet](https://ece-classes.usc.edu/ee459/library/datasheets/MCP6004.pdf)
