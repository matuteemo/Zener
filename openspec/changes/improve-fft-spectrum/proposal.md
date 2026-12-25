# Proposal

## Why

The FFT of the oscilloscope only shows a one-sided amplitude, its decibels do not say their reference, and it can show tones that do not exist. Content above half the sample rate folds back into the graph: at 50 kS/s, a square signal of 1.1 kHz has a false tone 29 dB below its fundamental, and a sine of 45 kHz appears at 5 kHz with almost its full height.

## What Changes

* **One-sided or two-sided view.** A button changes between 0 to `fs/2` and `-fs/2` to `fs/2`. For a tone of peak amplitude A:

  | View | Amplitude of each line | Power of each line |
  | :--- | :--- | :--- |
  | One-sided | A at `f` | A²/2 at `f` |
  | Two-sided | A/2 at `-f` and `f` | A²/4 at `-f` and `f` |

  The mean and the line at `fs/2` are never doubled. Both views hold the same total power.
* **Power spectrum.** The user chooses between amplitude and power of each line, in V² RMS (A² RMS for a current). A sine of 1 V peak has 0.5 V².
* **Decibels with their reference**, in the axis and in the peak readout:
  * Amplitude: `20 log10` relative to 1 V or 1 A peak.
  * Power: `10 log10` relative to 1 V² or 1 A² RMS, that is, dBV or dBA. A sine of 1 V peak reads -3.01 dBV.
* **All the samples count.** The transform keeps using every sample from `n = 0` to `N - 1`, and a requirement now says so. N stays a power of two.
* **Anti-alias filter for the FFT, with a button, off by default.** It acts before the signal is reduced to the sample rate. The waveform, its metrics and the multimeter do not change.
* **Oversampling factor M chosen by the user:** 1, 2, 4 or 8, and **4 by default**. While the filter is on, the run uses a maximum step of `1 / (M fs)`, and never one above 20 us. With the filter off, the step does not change.
  * A factor that needs a smaller step takes effect at the next *Play*, like a higher sample rate does today. Until then, the spectrum reports the factor in effect.
  * The filter removes the false tones of content up to about `(M - 0.4) fs`. The panel shows the step and this limit, so the user can balance protection and speed.
* **Nyquist limits in the panel.** The sample rate must be more than twice the highest frequency of the signal. The graph marks `fs/2` and, with the filter on, the valid range up to `0.4 fs`. With the filter off, or with a factor of 1, the panel warns that false tones are possible.

The view, the magnitude and the decibels belong to the panel and emit no command. The filter and its factor are settings of the oscilloscope, changed with `configure_oscilloscope`.

**Out of scope:**

* Power density (V²/Hz), power in watts or dBm, and the total power of a band.
* Other windows, averaging of spectra and a logarithmic frequency axis.
* A filter for the waveform. The scenario "False frequency" of `instruments` stays valid.

## Measurements

Made on 2026-12-24 with the `release` worker on an i5-12450H, at 50 kS/s, with 65 536 points and a filter that passes up to `0.4 fs` and stops from `0.6 fs`. The code was temporary and is not in the repository.

Highest false tone between 0 and 20 kHz, relative to the fundamental (square) or to 1 V (sines):

| Signal | Step | Without filter | With filter |
| :--- | :--- | :--- | :--- |
| Sine of 45 kHz | 20 us (M = 1) | -1.3 dB | -1.2 dB |
| Sine of 45 kHz | 10 us (M = 2) | -7.6 dB | -98 dB or lower |
| Sine of 95 kHz | 10 us (M = 2) | not measured | -1.0 dB |
| Sine of 95 kHz | 5 us (M = 4) | not measured | -106 dB or lower |
| Square of 1.1 kHz | 5 us (M = 4) | -29 dB | -65 dB |

The value for the square signal needs the mean of each interval before the filter. Interpolating between points, as the capture does today, only reaches -45 dB.

Cost of the step:

| Circuit | 20 us (M = 1) | 10 us (M = 2) | 5 us (M = 4) | 2.5 us (M = 8) |
| :--- | :--- | :--- | :--- | :--- |
| Op-amp stage, use of a core | 8 % | 13 % | 23 % | 42 % |
| LED rectifier, use of a core | 9 % | 15 % | 26 % | 48 % |
| Ladder of 50 sections, speed | 47 % | 48 % | 37 % | 20 % |
| Ladder of 200 sections, speed | 12.5 % | 12.3 % | 9.9 % | 5.4 % |

The first two circuits keep real time in all four columns.

**Not measured yet:** higher sample rates, several instruments, *Real-time* mode and other machines. At 1 MS/s, a factor of 4 needs a step of 0.25 us, and both light circuits already fall below real time at 0.625 us. The tasks include these measurements before the change is finished.

## Decisions

**Decided by `@developer` on 2026-12-24:**

1. The spectrum can be one-sided or two-sided.
2. Power is given per line in V² RMS, and moves from Phase 2 to Phase 1.
3. The anti-alias filter has a button and only acts on the FFT, with a valid range up to `0.4 fs`.
4. The step is configured with a factor over the sample rate, 4 by default.
5. Figures come from measurements, not from assumptions.

**Points to approve with this proposal:**

1. **References of the decibels:** 1 V or 1 A peak for amplitude, and dBV or dBA for power.
2. **Filter off by default**, so that opening the FFT does not slow a run.
3. **`docs/Proposal.md`:** sections 3 and 8 name the power spectrum in Phase 1. The other power analysis stays in Phase 2.
4. **Division of work:** `@claude` builds the domain part and leaves a handoff in `docs/sync/`. `@antigravity` builds the panel.
5. **Approved tests that must change:** those that expect a peak in plain `dB`, and those that build the spectrum settings, which gain two fields. Each one is shown for approval before it is touched.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `calc`: power of each line, one-sided and two-sided spectra, use of every sample and the anti-alias filter.
- `contracts`: anti-alias filter and oversampling factor in the spectrum settings.
- `instruments`: filtered signal for the spectrum, valid range and factor in effect.
- `session`: maximum step with the oversampling factor, and validation of the new settings.
- `ui/instruments`: view, magnitude, references of the decibels, filter, factor and Nyquist limits in the FFT tab.

## Impact

* **Code:** `specs/schemas/` and its generated code, and `modules/{calc,contracts,instruments,session,ui}`. The worker and its protocol do not change.
* **Commands:** `configure_oscilloscope` gains two fields inside `spectrum`.
* **Memory and processor:** each filtered channel keeps a second capture. The probe of the filter took between 1.6 and 8.3 ms for each simulated second and channel.
* **Dependencies:** none.
* **Existing circuits:** the same netlist and step while the filter is off.
