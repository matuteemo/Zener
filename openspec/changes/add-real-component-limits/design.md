# Design

## Context

See `proposal.md` for the motivation. Four facts shape the approach:

* A component is a JSON descriptor whose SPICE lines are filled in by the netlist compiler, so the models need no C++.
* A live run streams only the first sample of each 10 ms. The peak of a coil lasts far less, so the session never sees it.
* The worker already receives every step of the solver in memory.
* The schema generator supports maps of numbers only, and its `Pin` is shared with the format of the circuit.

"Prototype" below means a simulation with the project's ngspice 45.2 worker, never a measurement of a real part.

## Goals / Non-Goals

**Goals:** a real part behind each new model, overloads found even if they last one step, and no cost that breaks real time in ordinary circuits.

**Non-Goals:** predicting whether an overloaded part survives, junction temperature, stopping the run, and models faithful at frequencies that the step cannot represent.

## Decisions

### D1. Optional part data in the descriptor

| Field | Content |
| :--- | :--- |
| `part` | `manufacturer`, `number`, `package`, `datasheet` (URL) |
| `limits` | List of limits, see D2 |
| `tolerances` | Map from parameter to relative tolerance, such as `0.05` |
| `pads` | List of `pin`, `number` and electrical `type` |
| `sources` | List of `subject` and `origin`: data-sheet value, own fit or assumption |

All are optional and nothing reads `tolerances`, `pads` or `sources` yet except validation. They are stored now because they are cheap before projects can be saved.

The pads are a separate list and not fields of `Pin`, because `Pin` is also part of the circuit format. Electrical types use the twelve names of KiCad, so that the Phase 2 importer keeps them.

Alternative: a separate file per part. Rejected for now: each component has one part, and a second file adds a lookup without a use.

### D2. A limit names what it measures

Each entry of `limits` has:

* `name`, such as `collector_emitter_voltage`, and `quantity`: `voltage`, `current` or `power`;
* its measurement: `pins`, two pins whose voltage difference is measured, or `vector`, the text of an ngspice vector such as `@q{ref}[p]`;
* its maximum: `maximum`, a number, or `maximum_parameter`, a parameter that the user can edit;
* `either_sign`, for limits that apply in both directions.

A limit without `either_sign` compares the signed value, so the reverse voltage of a diode is the pair cathode, anode.

### D3. The worker finds the overloads

The compiler resolves each limit to nodes, vectors and a number, adds the `.save` line that a device vector needs, and returns them next to the netlist. The `start` message carries them. The worker evaluates them at every step and sends `overload` with the limit, the time and the value.

| Alternative | Result | Verdict |
| :--- | :--- | :--- |
| Session compares the streamed samples | 10 ms after a coil peak of 70 V, the voltage is back at 12 V | Misses short overloads |
| Peak detectors in the netlist | 50 resistors: 1.52 s per simulated second instead of 0.14 s (prototype, batch) | About ten times slower |
| Checks of ngspice itself | Absent in the current MOSFET model and without power for resistors; the messages go to an output that the worker discards | Incomplete |
| **Worker, at each step** | Streaming the power of 50 resistors, a bipolar transistor and a MOSFET kept real time without dropped samples (prototype, live) | Chosen |

The prototype measured the streaming of those vectors, not the evaluation itself, which adds a few operations per limit and step.

### D4. Each quantity has its own averaging

| Quantity | Compared value | Reason |
| :--- | :--- | :--- |
| Voltage | Every step | Breakdown is immediate |
| Current | Average of 10 ms | Continuous ratings; ignores the charge of small capacitances |
| Power | Average of 1 s | Heat accumulates; ignores a short peak |

The average is exponential and starts at zero. A 0.125 W resistor that takes 0.25 W warns after 0.7 s. **The two times are our judgment, not data-sheet values**, and they are constants in one place.

A limit reports once when it is first exceeded, and again, at most every 100 ms, while its highest value grows. The session keeps the highest value until the next start, so a short overload stays visible.

### D5. LM358

The first three stages stay as they are. The output stage becomes a source from the positive supply and a sink to the negative one:

* The source acts below the internal voltage minus 1.3 V, up to 40 mA. The sink acts above it plus 0.65 V, up to 20 mA. A constant sink of 30 uA lets the output approach the negative supply with a light load.
* Both transitions are smoothed over 5 mV, and the output has 100 pF. **Without them the solver stopped** in saturation, in the relaxation oscillator and in a slow follower.
* The current now flows between the supply pins by construction, which replaces the two sources added in PR #51.
* The quiescent current is 0.35 mA.

Defaults: gain 100 000, 0.7 MHz, 0.3 V/us, 3 mV. The new parameters are `source_drop`, `sink_drop`, `source_current`, `sink_current` and `quiescent_current`. With drops of 0 and very high currents, the amplifier is ideal again.

| Check (prototype) | Result | Reference |
| :--- | :--- | :--- |
| Inverting amplifier of 10, 100 Hz | 0.9998 V | 1 V |
| Saturation at 9 V and -9 V | 7.67 V, -8.32 V | No row at this supply |
| 4.8 V input, 1 kOhm, 5 V supply | 3.56 V | At least 3.5 V for 2 kOhm or more |
| Output shorted, 5 V supply | 39.6 mA | 40 mA typical, 60 mA maximum |
| 1 kOhm to 5 V, input near 0 V | 0.82 V | 0.75 V typical at 1 mA (LM358B) |
| Gain of 101 at 100 Hz and 990 Hz, 100 kHz | 100.4 and 71.1 | 100.5 and 71.4 |
| Relaxation oscillator | 45.2 Hz | 45.5 Hz |
| Slew rate of 5 V/ms | 4.76 V/ms | 5 V/ms |
| Ideal parameters, gain | 10.000 | 10 |

The slew result is close to the 5 % limit of its test, because the samples are 20 us apart.

Not modeled: input range, bias current, output impedance at high frequency and noise.

Alternative: MCP6002, the closest to the old values. Rejected by `@developer`: it does not accept 9 V or 12 V.

### D6. AD620

It follows the data sheet: two internal resistors of 24.7 kOhm in series with the external one, so the gain is `1 + 49.4 kOhm / RG`. Without that resistor both pins stay open and the gain is 1.

* The first stage has a gain-bandwidth product of 12 MHz, and the second a limit of 1 MHz and 1.2 V/us. This reproduces the published 12 kHz at a gain of 1000.
* The output ends 1.2 V below the positive supply and 1.1 V above the negative one, with 18 mA at most. The quiescent current is 0.9 mA.
* The reference pin has its real input of 20 kOhm. A divider of two 10 kOhm resistors on 5 V gives 3.01 V there instead of 2.5 V (prototype), which is a common mistake on real boards.

| Check (prototype) | Result | Data sheet |
| :--- | :--- | :--- |
| Gain of 1, 10, 100, 1000 | 0.999, 9.99, 99.9, 999.0 | Typical error of 0.03 to 0.4 % |
| Gain of 1000 at 12 kHz | 705.6 | -3 dB at 12 kHz, typical |
| Saturation at 15 V and -15 V, 10 kOhm | 13.79 V, -13.89 V | At least 13.6 V and -13.8 V |
| Output shorted | 18.0 mA | 18 mA |

Not modeled: input range, bias current, common-mode error and noise. Between gains of 10 and 100 the bandwidth is only approximate.

Source: Analog Devices, AD620 data sheet, Rev. H, read from a third-party copy at <https://www.sparkfun.com/datasheets/Components/AD620.pdf>, because the site of the maker did not answer.

### D7. LEDs by color

Five descriptors instead of a color parameter, because parameters are numbers and each color is a different part with its own limits.

| Component | Part | IS | N | RS | Voltage at rated current |
| :--- | :--- | ---: | ---: | ---: | :--- |
| `led_red` | WP7113SRD/D | 1.88e-17 | 2 | 3 | 1.85 V at 20 mA |
| `led_yellow` | WP7113YD | 2.94e-18 | 2 | 10 | 1.95 V at 10 mA |
| `led_green` | WP7113ZGC | 5.10e-15 | 4 | 15 | 3.3 V at 20 mA |
| `led_blue` | WP7113QBC/D | 9.12e-15 | 4 | 18 | 3.3 V at 20 mA |
| `led_white` | WP7113QWC/D | 5.10e-15 | 4 | 15 | 3.3 V at 20 mA |

These are our fits and reproduce the typical voltage. Changing `led` itself was rejected: its 12.75 mA are in approved tests of four modules.

### D8. Breakdown

* **MOSFETs** move to the VDMOS model of ngspice with the same threshold, transconductance, resistance and channel length. In the prototype the N-channel currents match to four digits in saturation and in the linear region. At 1.5 V of gate the current is 8.6 nA instead of 0, below the 1 uA of the spec. The coil peak falls from 16 kV to 70 V.
* **Bipolar transistors** get a diode between base and emitter, because their ngspice model has no breakdown. It uses the guaranteed minimum, 6 V for the NPN and 5 V for the PNP. A real part usually breaks later, so a circuit above it is shown at its worst.
* Collector and emitter get only a warning. The typical value is not published.
* The new parameters are `breakdown_voltage` in the MOSFETs (70 V and 45 V) and `emitter_base_breakdown` in the bipolar ones.

### D9. Shipped limits

| Component | Part | Voltage | Current | Power |
| :--- | :--- | :--- | :--- | :--- |
| `resistor` | - | - | - | `power_rating`, 0.25 W |
| `capacitor` | - | `voltage_rating`, 25 V, both signs | - | - |
| `diode` | 1N4148 | 75 V reverse | 200 mA | 500 mW |
| Colored LEDs | See D7 | 5 V reverse | 30 mA, green 25 mA | - |
| `npn` | 2N3904 | 40 V CE, 6 V EB | 200 mA | 625 mW |
| `pnp` | 2N3906 | 40 V EC, 5 V BE | 200 mA | 625 mW |
| `nmos` | 2N7000 | 60 V DS, 20 V GS both signs | 200 mA | 350 mW |
| `pmos` | BS250P | 45 V SD, 20 V GS both signs | 230 mA | 700 mW |
| `op_amp` | LM358 | 32 V supply; inputs at most 0.3 V below the negative supply | - | - |
| `instrumentation_amplifier` | AD620 | 36 V supply, 25 V between inputs both signs | - | - |

Where makers differ, the lower value is used. Ratings are for 25 °C. The 0.25 W and 25 V are common values, not those of a part, and the user edits them.

## Risks / Trade-offs

* [A warning at a guaranteed minimum can be pessimistic] → It is a design limit, not a prediction. The text says "exceeds its maximum", never "destroyed".
* [Silence could be read as safety] → A component without limits must not look checked. The interface says that it has no ratings.
* [Not every device vector was tried live, only those of a resistor, a bipolar transistor and a MOSFET] → Task 1.2 checks the diode before the format is fixed.
* [Amplifier models were tested only in the circuits of D5 and D6] → The tests repeat them live, and add a comparator and a bridge.
* [A false step of the solver could trigger a voltage warning] → The circuits inside their limits of the specs must stay silent.
* [Large circuits have many limits] → The live test with 50 resistors must keep real time.
* [The sources keep their ideal 0.1 Ohm, so currents can be far above those of a battery] → Out of scope. The warning still appears.

## Migration Plan

No saved projects exist. A placed component without a new parameter takes its default value, so the JSON circuits of the tests stay valid. Client and worker are built together, and the protocol version rejects a mix. Reverting the change restores the previous behavior.
