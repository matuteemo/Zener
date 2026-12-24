# ui/plots Specification

## Purpose

Plots the signals of a simulation against time and lets the user choose which ones to show and compare. The rest of the window is in [ui](../spec.md).

## Requirements

### Requirement: Signal graph
The signal graph SHALL plot one selected signal, and optionally a second one to compare it with, against time over a trailing 5-second window, showing SI engineering units (`n`, `µ`, `m`, base `V` or `A`) and mapping known samples proportionally inside the plot area. Signals whose total variation is at most `max(1e-6 * |v|, 1e-12)` SHALL be treated as constant and centered vertically without amplifying solver noise, and empty input SHALL render cleanly.

#### Scenario: Known samples
- **WHEN** the graph receives samples rising from 0 to 12.75 mA between 0 s and 4 s
- **THEN** the plotted point at 4 s lies to the right of and above the plotted point at 0 s, and pixels along the trace are drawn inside the plot area

#### Scenario: Constant signal
- **WHEN** the graph receives samples that all have the value 5 V
- **THEN** every sample maps to the vertical center of the plot area and the trace renders without error

#### Scenario: Nearly constant signal
- **WHEN** the graph receives samples around 1.43388 V varying by 1e-9 V
- **THEN** every sample stays near the vertical center instead of spanning the full height of the plot area

#### Scenario: No samples
- **WHEN** the graph receives no samples
- **THEN** it renders an empty state without error

#### Scenario: Two signals with the same unit
- **WHEN** the graph shows an input of 1 V and an output of 4 V
- **THEN** both use the same time axis and the same scale, and each trace has its own color and its latest value

#### Scenario: Overlapping signals
- **WHEN** both traces have the same shape and place
- **THEN** the second one is dashed, so both are visible

#### Scenario: Long name
- **WHEN** the name of a signal does not fit beside its latest value
- **THEN** the name is shortened and the value stays readable

#### Scenario: Two signals with different units
- **WHEN** the graph shows a voltage and a current
- **THEN** each one uses its own scale, with the axis of the second one on the right

#### Scenario: Comparison removed
- **WHEN** the second signal is removed
- **THEN** the graph is the same as before it was added

### Requirement: Comparison selector
The main window SHALL offer in *Compare with* the same signals as the signal selector, and plot the chosen one together with the main signal. It SHALL be disabled while no main signal is chosen. A compared signal SHALL follow the rules of the main one on pause, on stop and when the circuit changes.

#### Scenario: Input and output of an amplifier
- **WHEN** the user chooses the input as the signal and the output in *Compare with* during a run
- **THEN** the graph shows both signals

#### Scenario: No main signal
- **WHEN** the user chooses `None` as the main signal
- **THEN** *Compare with* is disabled and changes to `None`, and the graph shows no signal

#### Scenario: Stop
- **WHEN** a run with two chosen signals is stopped
- **THEN** the graph is empty and both signals stay chosen
