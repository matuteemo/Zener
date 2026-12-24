# Design

## Context

See `proposal.md` for the motivation. The relevant present state:

* `SpiceSimulator` keeps the last sample of every 10 ms, for 5 s.
* The live transient has a fixed maximum step of 20 us, and only a new run can change it.
* The worker streams every channel at every step through a ring of 65 536 samples.
* A pin without a connection prevents the simulation.

The figures below come from throwaway probes run on 2026-12-23 against the current code in `Release`, on an i5-12450H (8 cores, 12 threads). The tests of this change must reproduce those that become requirements.

## Goals / Non-Goals

**Goals:** readings that can be compared with a hand calculation, and settings that change during a run whenever physics allows it.

**Non-Goals:** the noise, quantization and probe effects of a real instrument.

## Decisions

### D1. Structure

```mermaid
flowchart TD
    W[zener-spice-worker] -->|full rate: measured channels<br/>every 10 ms: the rest| S[sim]
    S -->|ISimulator| E[session]
    E -->|steps| I[instruments]
    I --> C[calc]
    I -->|view, spectrum, reading| E
    E -->|copy of the samples| F[spectrum thread]
    F --> C
    E -->|ISession| U[zener-ui]
```

* `calc` has pure functions and small stream processors. It depends only on `contracts`.
* `instruments` keeps the captures and answers the views. It depends on `calc` and `contracts`. It gets its samples from the session through the `ISimulator` port, so the edge `instruments --> sim` of `docs/Proposal.md` §4.3 is not needed.
* `session` owns one instrument object for each placed instrument.

### D2. Electrical model

One fixed set of SPICE lines for each instrument, for every setting. A controlled source copies the difference between an input and the reference into an internal node, so each input is a single channel even without ground. For `XSC1`:

```spice
RXSC1_1 {pin.channel_1} {pin.reference} 10meg
EXSC1_1 XSC1_1 0 {pin.channel_1} {pin.reference} 1
```

The multimeter has three inputs, as a real one:

* **Voltage:** 10 MOhm between `volt_ohm` and `common`.
* **Current:** a shunt of 10 mOhm between `ampere` and `common`.
* **Resistance:** a test source of 1 V behind 10 kOhm on `volt_ohm`, switched by an external input like the one of a switch. The function can therefore change without a new run.

`R = 1 / (I / V - 1 / input_resistance)`, with the voltage and the test current at the input. Results of the probe:

| Check | Expected | Result |
| :--- | :--- | :--- |
| Resistance of 1, 100, 10 k, 1 M, 10 M and 100 MOhm | the same | the same, to six digits |
| Current of 5 V and 1 kOhm | 4.99995 mA | 4.99995 mA |
| Voltage between two nodes without ground | 1.66656 V | 1.66656 V |
| 5 V through 1 MOhm into a channel | 4.54545 V | 4.54545 V |
| Instrument with every input open | 0 | 0, no singular matrix |
| Isolated resistor of 10 kOhm, without a path to the ground | 10 kOhm | the run fails with a singular matrix |
| The same, with 1 TOhm from `common` to the ground | 10 kOhm | 10 kOhm |

An oscilloscope whose reference hangs from the circuit without a path to the ground showed the same warning without that resistance and none with it. For this reason both models have a resistance of 1 TOhm from `reference` or `common` to the ground. The readings from 1 Ohm to 10 MOhm do not change with it.

Resistance is reported as over range above 100 MOhm. A voltage outside the range from 0 to 1 V or a test current below 0 means that the circuit has its own supply, so there is no valid reading. The probe gave -0.14 mA on a node of 2.5 V.

Alternative: a component for each function. Rejected: it cannot change its function during a run, and it is not how the real instrument looks.

### D3. Pins that can stay unconnected

A descriptor lists its `open_pins` and its `grounded_pins`. Without a connection, the first ones get their own node and the second ones join the ground. Every other pin still prevents the simulation. Only `reference` and `common` are grounded.

Joining every free pin to the ground was rejected: a free `ampere` pin would join `common` to the ground through 10 mOhm and short the circuit.

### D4. Two rates in the worker

| Circuit at 20 us | Channels | Speed | Dropped samples in 2.2 s |
| :--- | :--- | :--- | :--- |
| 50 resistors, every channel | 151 | 99 % | 7.8 million |
| 100 resistors, every channel | 301 | 68 to 76 % | 14 million |
| 100 resistors, two channels | 2 | 99 % | 0 |

* `start` gains `reduced_interval` (seconds, 0 to stream everything) and `full_channels`. The first sample of each interval of a reduced channel is sent, and every sample of a full one. With 0 the worker behaves as today, so the tests that use `SimClient` keep their meaning.
* A new message `set_full_channels` replaces the list during a run, so that a net can be chosen without stopping.
* The protocol becomes version 3.
* The session uses an interval of 10 ms, which gives the signal graph the same 500 samples.
* The ring grows to 262 144 samples (6 MB). Two channels at 1 MS/s fill it in 131 ms instead of 33 ms, which covers a slow frame.
* Dropped samples mark the captures of that moment as incomplete, and the view says so.

Alternative: only a larger ring. Rejected: it does not recover the lost speed.

### D5. Capture

Each channel processes every step in this order, in constant time:

```mermaid
flowchart TD
    A[Simulation steps] --> B[Low-pass filter]
    B --> C[Resampling at the sample rate]
    C --> D[Memory: 262 144 samples]
    D --> E[View, metrics and spectrum]
```

* **Filter:** first order, exact for a signal that is linear between steps, so an uneven step adds no error. At its cutoff the probe gave 0.7071 for 100 Hz, 0.7058 for 1 kHz and 0.675 for 5 kHz. The last error comes from having 10 steps in each cycle. 250 000 samples take 2.5 ms.
* **Resampling:** linear interpolation at uniform times. As in a real instrument, a rate that is too low shows a false frequency; the bandwidth is the remedy.
* **Memory:** a ring of 262 144 samples, the largest spectrum. It holds 5.2 s at 50 kS/s and 0.26 s at 1 MS/s. Each sample is written twice, so the latest ones are always contiguous without moving the memory. A full channel takes 9 MB.
* A new rate, bandwidth or source starts an empty capture.

**Rate above 50 kS/s.** The maximum step is `min(20 us, 1 / highest rate)` of the placed instruments when the run starts. During a run the effective rate is limited by that step, and the view gives it next to the requested one. Speed of a run with two channels:

| Rate | 10 resistors | 100 resistors | 1 op-amp | 5 op-amps |
| :--- | :--- | :--- | :--- | :--- |
| 50 kS/s | 99 % | 99 % | 99 % | 99 % |
| 100 kS/s | 99 % | 52 % | 99 % | 74 % |
| 200 kS/s | 99 % | 27 % | 99 % | 37 % |
| 500 kS/s | 83 % | 11 % | 59 % | 14 % |
| 1 MS/s | 42 % | 5 % | 30 % | 7 % |

Three cases ran at the same time; two of them repeated alone were 4 and 8 points faster.

### D6. Metrics

* Integrals treat the signal as linear between samples. With 50 samples in a cycle the RMS is 0.13 % low, with 20 it is 0.8 % low and with 10 it is 3.2 % low. The requirement is therefore 1 % up to a twentieth of the sample rate.
* A cycle starts where the signal rises through the middle between its minimum and its maximum, after having been below it by 10 % of its peak-to-peak value. The crossing is interpolated.
* A signal that varies less than the limit of the signal graph is constant and has no frequency.
* The oscilloscope measures the whole cycles inside its window. The multimeter measures the latest whole cycles that cover at least 0.2 s, or the latest 0.2 s without cycles, so it follows a change quickly and still reads slow signals. If the latest 0.2 s are constant it uses only them, so old switch edges do not count as cycles. A square wave below about 2.5 Hz therefore reads its present level instead of its mean.

### D7. Spectrum

An own radix-2 transform with a Hann window over the latest samples of the capture. The number of points is a power of two from 4 096 to 262 144, **65 536 by default**. Measured with ten spectra of both channels each second, on a separate thread, during a run of 100 resistors:

| Points | Resolution at 50 kS/s | Signal needed | Time, median | One core | Limited to one physical core |
| :--- | :--- | :--- | :--- | :--- | :--- |
| 4 096 | 12.2 Hz | 0.08 s | 0.1 ms | 0.2 % | 0.2 % |
| 16 384 | 3.05 Hz | 0.33 s | 0.5 ms | 0.6 % | 0.7 % |
| **65 536** | **0.76 Hz** | **1.3 s** | **2.9 ms** | **3 %** | **4 %** |
| 131 072 | 0.38 Hz | 2.6 s | 8.2 ms | 8 % | 9 % |
| 262 144 | 0.19 Hz | 5.2 s | 19 ms | 20 % | 20 % |
| 524 288 | 0.10 Hz | 10.5 s | 40 ms | 40 % | 46 %, the run falls to 92 % |
| 1 048 576 | 0.05 Hz | 21 s | 93 ms | 94 % | 98 %, the run falls to 76 % |

* The frame of the main thread stayed below 0.5 ms (p99) in every case, so the thread isolates the interface. On one physical core with two threads, the run slows once the spectrum uses about half of a core.
* **Maximum:** 262 144 is the largest size that never slowed the run with one oscilloscope. With four it used 82 % and the run fell to 80 %, so a size limit is not enough.
* **Load limit:** the spectra of all the instruments share one thread. A round starts at least 100 ms after the start of the previous one, and at least four times as long as that one took. They therefore use at most a quarter of a core, on any machine: four oscilloscopes at the maximum refresh about three times a second instead of ten.
* **Default:** 65 536 resolves less than 1 Hz, fills in 1.3 s and costs 14 % of a core even with four oscilloscopes.
* **Resolution** is the sample rate divided by the points. A lower rate also refines it, at the cost of its range and of a longer signal.
* **Filling:** until the capture has all the points, the largest power of two available is used. The result says how many points it used.

**Thread.** The session thread copies the samples that a spectrum needs and hands them over. The spectrum thread only sees that copy. The result returns to the session thread in its next `advance()`, with an event, as `AGENTS.md` §3.6 asks. A result of an earlier capture or run is discarded. The thread only works while an oscilloscope has its spectrum enabled.

The highest line of the window alone can be 15 % low when the frequency falls between two lines. The peak is therefore interpolated from its two highest lines: the probe had no visible error in amplitude or frequency for a pure sine.

Alternative: FFTW. Rejected: a dependency for about forty lines.

### D8. Settings and commands

* `configure_oscilloscope` and `configure_multimeter` carry the UUID of the component and all of its settings, so a replay does not depend on earlier values.
* The settings are an optional field of the component in the circuit. They are saved, copied and deleted with it. Without the field, the default values apply.
* A chosen source is `{component_id, pin}` for the net of that pin or `{component_id}` for the current of a component. The index of a net is not stable. If that component is deleted, the channel returns to its wired pin.
* These commands are accepted during a run. They do not change the netlist.
* The generator learns enumerations of texts, for the slope, the trigger mode and the function.

### D9. View of the oscilloscope

* The window has 10 horizontal divisions, up to 0.5 s each. The trigger is in its center, moved by the delay.
* The query receives a number of columns and returns the minimum and the maximum of each one, so narrow peaks are never lost. Reducing 250 000 samples and measuring them takes 0.9 ms.
* The trigger is the latest crossing with a complete window after it. In automatic mode, without one, the window shows the latest samples. In normal mode, it keeps the last triggered window.
* While paused, the memory stays, so time per division and delay act as zoom and pan.
* Cursors are a matter of the panel. They do not enter the settings.

## Risks / Trade-offs

* [High rates slow the whole run] → 50 kS/s by default, a warning in the panel and the speed that the window already shows.
* [Switched channels lose the previous 5 s] → the capture starts empty and the view says since when it has samples.
* [Domain tests pass before the interface exists, and the UI tests that go through every shipped component fail] → one branch and one pull request, opened after the interface is finished.
* [A capture shorter than the points] → the spectrum says how many it used and its resolution.
* [More than four instruments with the largest spectrum] → a frame can exceed 4 ms, see the last table.

## Measurements of the finished domain

Real session in `Release`, a frame each 16.7 ms that advances the session and reads every view with 800 columns, every spectrum and every reading. Both channels observe a chosen net at 50 kS/s.

| Resistors | Oscilloscopes | Multimeters | Points | Speed | Frame, p99 | Spectrum thread | Renewals |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| 100 | 0 | 0 | none | 100 % | 0.13 ms | 0 % | none |
| 200 | 0 | 0 | none | 61 % | 0.17 ms | 0 % | none |
| 100 | 1 | 1 | 65 536 | 100 % | 0.55 ms | 7 % | 10.0/s |
| 200 | 1 | 1 | 65 536 | 59 % | 0.53 ms | 6 % | 10.0/s |
| 100 | 2 | 2 | 65 536 | 99 % | 1.03 ms | 15 % | 10.0/s |
| 100 | 4 | 0 | 65 536 | 101 % | 1.32 ms | 23 % | 8.6/s |
| 200 | 4 | 0 | 65 536 | 61 % | 1.39 ms | 21 % | 9.0/s |
| 100 | 1 | 0 | 262 144 | 101 % | 1.14 ms | 23 % | 5.6/s |
| 200 | 2 | 2 | 262 144 | 59 % | 2.23 ms | 23 % | 7.0/s |
| 100 | 4 | 0 | 262 144 | 100 % | 3.9 ms | 24 % | 1.8/s |
| 200 | 4 | 0 | 262 144 | 59 % | 3.6 ms | 25 % | 2.8/s |
| 200 | 4 | 4 | 262 144 | 53 % | 4.7 ms | 24 % | 3.2/s |

* 200 resistors do not reach real time, with or without instruments: the instruments cost two points at most, except in the last row.
* The copy of a channel takes 0.03 ms for 65 536 points and 0.12 ms for 262 144.
* No run dropped a sample.
* The first version moved the memory of every channel at the same time and reached 7 ms (p99) with four oscilloscopes. The ring removed those peaks.
