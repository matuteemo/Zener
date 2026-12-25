# Design

## Context

See [proposal.md](proposal.md) for the motivation, the scope and the cost of the step. Today:

* `calc::spectrumOf` removes the mean, applies a Hann window of period N, transforms every sample from `n = 0` to `N - 1` and returns one-sided peak amplitudes.
* `instruments::Capture` reduces the uneven points of the simulator to `fs` with straight lines between them and no filter. View, metrics and spectrum read that capture.
* The step of a run is `min(20 us, 1 / fs)` over all the instruments, and cannot change during it.
* `SpectrumPlot` converts to decibels in `ui`.

## Goals / Non-Goals

**Goals:**

* One transform serves every view, so changing the view costs no new spectrum.
* The figures of the specs come from measurements with the real worker.
* `calc` and `instruments` stay free of Qt, and the worker and its protocol stay as they are.

**Non-Goals:**

* Exact amplitudes with a factor of 1, or between `0.4 fs` and `0.5 fs`.

## Decisions

### D1. Path of the signal

```mermaid
flowchart TD
    A[Points of the simulator, step up to 1 / M fs] --> B[Bandwidth of the channel]
    B --> C[Capture at fs]
    B --> D[Anti-alias filter]
    C --> E[View and metrics]
    D --> F[Filtered capture at fs]
    C -->|filter off| G[Spectrum thread]
    F -->|filter on| G
    G --> H[One-sided amplitudes]
    H --> I[Sides, magnitude and decibels]
    I --> J[Panel]
```

The filtered capture only exists while the filter is on. It starts empty when the filter is turned on, and when the rate, the bandwidth or the source of the channel changes. It stores the filtered samples in a second `Capture`, whose resampler leaves them as they are because they are already at `fs`.

Alternative: filter the capture for everything. Rejected: it changes the waveform, and the scenario "False frequency" of `instruments` would no longer hold.

### D2. Anti-alias filter

`calc::AntiAliasFilter` works in three steps:

1. **Curve between points.** A cubic between points whose steps are similar (the longest of three neighbors is at most twice the shortest), and a straight line otherwise. Its slopes are those of the parabola through three points.
2. **Mean of each cell** of a uniform grid at `G fs`, exact for that curve. `G` is `max(8, ceil(R / fs))`, where `R` is the inverse of the step of the run.
3. **Symmetric FIR** with a Kaiser window for 80 dB, which passes up to `0.4 fs` and stops from `0.6 fs`. It keeps one of each `G` values. It has 201 coefficients for `G = 8`.

The stop band starts at `0.6 fs` because content between `0.5 fs` and `0.6 fs` folds above `0.4 fs`, outside the valid range. The grid follows the step so that a low `fs`, with many points in each sample, is also protected.

Measured with the `release` worker at 50 kS/s, 65 536 points and `G = 8`:

| M | Error at 10 kHz | Error at 19.9 kHz | Highest false tone of a 1.1 kHz square |
| :--- | :--- | :--- | :--- |
| 1 | -2.80 % | -28.25 % | -64.6 dBc |
| 2 | -0.28 % | -3.05 % | -68.5 dBc |
| **4** | **-0.11 %** | **-0.59 %** | **-69.0 dBc** |
| 8 | -0.10 % | -0.42 % | -69.0 dBc |

A sine of 45 kHz leaves -100.9 dB with M = 2 and -95.3 dB with M = 4, and one of 95 kHz leaves -115.7 dB with M = 4.

Alternatives measured with M = 4, and with a grid of 4 or 16:

| Curve and grid | Error at 19.9 kHz | Square: false tone | Square: worst harmonic |
| :--- | :--- | :--- | :--- |
| Value at each cell with straight lines, G = 4 | not measured | -44.6 dBc | +0.00 dB |
| Mean of straight lines, G = 4 | -4.77 % | -65.0 dBc | -0.13 dB |
| Mean of the cubic everywhere, G = 16 | -0.28 % | -53.5 dBc | +1.45 dB |
| Mean of a monotone cubic, G = 16 | -0.47 % | -68.9 dBc | -0.01 dB |
| **Mean of the chosen curve, G = 16** | **-0.28 %** | **-69.0 dBc** | **-0.01 dB** |

The cubic everywhere overshoots at fast edges. The monotone one flattens the peaks of a sine: at 95 kHz it leaves -71 dB instead of -113 dB.

### D3. Factor and step

* `InstrumentBench::maximumStep` uses `1 / (M fs)` for an oscilloscope with the filter on, whether or not its spectrum is enabled, and `1 / fs` otherwise. The limit of 20 us stays. This lets the user open the FFT later in the same run.
* A run uses one step for all the instruments, so the factor in effect is `1 / (step fs)`. It can be higher than the chosen one, and is not always a whole number.
* Content at `f` folds around `1 / step`, which gives the limit `(M - 0.4) fs`, with the factor in effect.
* `instruments` offers the step that some settings need and the limits of a run as plain functions. The panel shows both without repeating the formulas. The view of the oscilloscope carries the limits in effect.

Alternative: a step in microseconds. Rejected by `@developer`: a change of `fs` could remove the protection unnoticed.

### D4. Views of one spectrum

`calc::Spectrum` keeps its one-sided amplitudes. For a real signal the negative frequencies mirror the positive ones, so nothing is lost. A function of `calc` gives the lines for the chosen sides and magnitude. With `A` as the one-sided amplitude and `N` as the number of samples:

| Line | Amplitude, one side | Amplitude, two sides | Power, one side | Power, two sides |
| :--- | :--- | :--- | :--- | :--- |
| 0 and `fs/2` | A | A | A² | A² |
| The others | A | A/2 | A²/2 | A²/4 |

* Two sides have N lines, from `-fs/2` up to one line before `fs/2`, so the line at `fs/2` appears once.
* The highest peak keeps its interpolation. Its height is converted with the same table, and with two sides it is given at its positive frequency.
* With the filter on, the peak is searched up to `0.4 fs`, because beyond it the amplitudes are not valid. `spectrumOf` receives that limit.
* `calc` also gives the decibels, so that the panel and the future MCP server share one reference.

The height of a line is the power of a tone on it. A sum over a band would need to be divided by 1.5, the noise bandwidth of the window. That sum is out of scope.

Alternative: compute each view in the spectrum thread. Rejected: a held display could not change its view, and each toggle would wait for a new spectrum.

### D5. Samples from 0 to N - 1

The transform already uses them all. The Hann window of period N gives `n = 0` a weight of zero, as its definition says. That is not a lost sample: a window of period N is what makes a tone with whole cycles fall on exactly three lines, and it already works, so it gets no new test.

### D6. Settings

`SpectrumSettings` gains `anti_alias` (boolean) and `oversampling` (integer) in `circuit.json` and `commands.json`, both required like the others. The default is off, with a factor of 4. `instruments::validate` accepts 1, 2, 4 and 8, because the generator only knows enumerations of texts. There are no project files yet, so nothing has to be migrated.

Sides, magnitude and decibels stay in the panel.

### D7. Panel (`@antigravity`)

The FFT tab gains toggles for sides, magnitude and anti-alias, the choice of factor, and the limits. The layout and the look are decisions of `@antigravity`, inside the `ui/instruments` spec. The handoff note names the functions and the queries that it uses.

## Measurements

Release build, i5-12450H, *Accurate* mode unless stated, a square signal of 1.1 kHz and both channels in use. A frame is `advance` plus the view of every oscilloscope, 60 times a second, without the painting of the window. "Off" is the filter turned off.

### Frames at 50 kS/s

Light circuit, 65 536 points. Every case ran at 100 % of real time and lost no samples.

| Oscilloscopes | p99, off | p99, M = 1 | p99, M = 2 | p99, M = 4 | p99, M = 8 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| 1 | 0.27 ms | 0.90 ms | 0.59 ms | 0.69 ms | 0.87 ms |
| 2 | 0.50 ms | 1.02 ms | 1.05 ms | 1.20 ms | 1.51 ms |
| 4 | 1.01 ms | 1.95 ms | 2.06 ms | 2.28 ms | 2.92 ms |

The longest frame with the filter on took 3.92 ms, with four oscilloscopes and M = 8.

### High rates

One oscilloscope and a light circuit, with 65 536 points at 200 kS/s and 262 144 at 1 MS/s. The false tone is the highest one up to `0.4 fs`. With the filter on, what is left is the skirt of the fundamental, so the figure is an upper limit.

| Rate | M | Step | Speed | p99 of a frame | False tone |
| :--- | :--- | :--- | :--- | :--- | :--- |
| 200 kS/s | off | 5 us | 100 % | 0.51 ms | -41.3 dBc |
| 200 kS/s | 1 | 5 us | 100 % | 1.34 ms | -88.7 dBc |
| 200 kS/s | 2 | 2.5 us | 100 % | 1.84 ms | -88.7 dBc |
| 200 kS/s | 4 | 1.25 us | 100 % | 2.90 ms | -88.7 dBc |
| 200 kS/s | 8 | 0.625 us | 54 % | 1.51 ms | -88.7 dBc |
| 1 MS/s | off | 1 us | 85 % | 1.39 ms | -55.8 dBc |
| 1 MS/s | 1 | 1 us | 85 % | **5.19 ms** | -83.6 dBc |
| 1 MS/s | 2 | 0.5 us | 43 % | 3.33 ms | -83.6 dBc |
| 1 MS/s | 4 | 0.25 us | 21 % | 2.52 ms | -83.6 dBc |
| 1 MS/s | 8 | 0.125 us | 11 % | 2.18 ms | -83.6 dBc |

With four oscilloscopes, the p99 at 200 kS/s is 4.96 ms with M = 1, 5.53 ms with M = 2 and 5.82 ms with M = 4 (73 % of real time). At 1 MS/s it is 12.49 ms with M = 1 and 5.42 ms with M = 4 (15 %).

The ladder of 200 sections at 200 kS/s runs at 3.9 % of real time with the filter off and with M = 1, 3.2 % with M = 2, 2.2 % with M = 4 and 1.3 % with M = 8.

### Real-time mode at 50 kS/s

The session always starts in *Accurate* mode, so this was measured with the client of the simulator. *Real-time* mode does not raise the step above the one that the filter needs.

| Circuit | M | Speed, *Accurate* | Speed, *Real-time* | False tone, *Accurate* | False tone, *Real-time* |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Light | off | 100 % | 100 % | -29.2 dBc | -29.2 dBc |
| Light | 1 | 100 % | 100 % | -59.8 dBc | -59.7 dBc |
| Light | 2 | 100 % | 100 % | -68.7 dBc | -68.9 dBc |
| Light | 4 | 100 % | 100 % | -78.9 dBc | -78.9 dBc |
| Light | 8 | 100 % | 100 % | -78.8 dBc | -78.8 dBc |
| Ladder of 200 | off | 4.4 % | 27.8 % | -29.2 dBc | -29.2 dBc |
| Ladder of 200 | 1 | 4.4 % | 27.6 % | -78.8 dBc | -77.5 dBc |
| Ladder of 200 | 2 | 4.3 % | 17.9 % | -78.8 dBc | -78.9 dBc |
| Ladder of 200 | 4 | 3.9 % | 10.3 % | -78.8 dBc | -78.9 dBc |
| Ladder of 200 | 8 | 3.2 % | 5.5 % | -78.8 dBc | -78.8 dBc |

## Risks / Trade-offs

* [The filter costs time in the session thread, which is the main thread of the window] → At 50 kS/s the p99 of a frame stays below 4 ms with four oscilloscopes. At 200 kS/s with four, or at 1 MS/s, it does not: see the measurements.
* [A smaller step slows heavy circuits] → The filter is off by default, the factor can be lowered and the panel shows the step.
* [A factor of 1 with the filter on loses up to 28 % near `0.4 fs`] → The panel warns, and the default is 4.
* [High rates need very small steps: 0.25 us for 1 MS/s and a factor of 4] → Measured: even a light circuit runs at 21 % of real time. `@developer` decides whether the factor needs a limit.
* [Content above `(M - 0.4) fs` still folds] → The panel shows that limit.
* [A second capture for each filtered channel, about 9 MB] → It only exists while the filter is on.
