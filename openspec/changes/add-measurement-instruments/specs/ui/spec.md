# Spec Delta

## MODIFIED Requirements

### Requirement: Component symbols
Every shipped component SHALL have its own symbol. Its leads SHALL end at the pins that its descriptor gives, in every rotation, and a preview SHALL match the placed component.

#### Scenario: Leads of every component
- **WHEN** each shipped component is drawn in its four rotations
- **THEN** a lead ends at the position of each of its pins

#### Scenario: Different symbols
- **WHEN** two different shipped components are drawn
- **THEN** their symbols are different

#### Scenario: Reference of a new component
- **WHEN** a capacitor, an inductor, a diode, a transistor, a push button, a potentiometer, an operational amplifier, an oscilloscope and a multimeter are placed in an empty circuit
- **THEN** their references start with `C`, `L`, `D`, `Q`, `S`, `RV`, `U`, `XSC` and `XMM`

### Requirement: Component menus
The window SHALL offer every shipped component in the menus *Sources*, *Passives*, *Switches*, *Semiconductors* and *Instruments*. They SHALL be disabled while the simulation is running or paused.

#### Scenario: Every component offered
- **WHEN** the user opens the menus
- **THEN** each of the nineteen shipped components is in exactly one of them and choosing it starts its placement

## ADDED Requirements

### Requirement: Instrument panels
A double click on an instrument SHALL open its panel in any simulation state. Each instrument SHALL have its own panel, several SHALL be able to be open at once, and every change of a setting SHALL be a command.

#### Scenario: Two instruments
- **WHEN** the user double clicks an oscilloscope and a multimeter during a run
- **THEN** both panels are open and show live values

#### Scenario: Instrument deleted
- **WHEN** an instrument with an open panel is deleted
- **THEN** its panel closes

#### Scenario: Rejected setting
- **WHEN** the session rejects a setting
- **THEN** the panel shows the error and the previous value

### Requirement: Oscilloscope panel
The panel SHALL show both channels on a grid with ten horizontal divisions and the chosen number of vertical ones, the place of the trigger and the metrics of each channel, with its minimum and maximum. It SHALL offer every setting of the oscilloscope.

#### Scenario: Volts per division
- **WHEN** a signal of 4 V from peak to peak is shown with 1 V per division, and then with 2 V per division
- **THEN** it covers four divisions, and then two

#### Scenario: Source list
- **WHEN** the user opens the source of a channel
- **THEN** it offers its wired pin and the same nets and currents as the signal selector

#### Scenario: Rate for the next run
- **WHEN** the chosen sample rate is higher than the effective one
- **THEN** the panel shows both and says that the rate needs a new run and can slow it

#### Scenario: Incomplete view
- **WHEN** the view is incomplete or has no trigger
- **THEN** the panel says so

### Requirement: Cursors
The oscilloscope panel SHALL offer two time cursors and two value cursors that the user drags, and show the difference between them. Moving a cursor SHALL NOT emit a command. The time cursors SHALL keep their place on the screen while the simulation runs.

#### Scenario: One cycle
- **WHEN** the time cursors are one cycle of a 1 kHz sine apart
- **THEN** the panel shows 1 ms and 1 kHz

### Requirement: Spectrum display
The oscilloscope panel SHALL be able to show the spectrum of its channels, with the frequency and amplitude of the highest peak. It SHALL offer the number of points, and show the resolution and the duration of signal that it needs.

#### Scenario: Peak
- **WHEN** a sine of 1 V and 1 kHz is observed and the spectrum is shown
- **THEN** the panel shows a peak of 1 V at 1 kHz

#### Scenario: Number of points
- **WHEN** the user chooses 262144 points at 50 kS/s
- **THEN** the panel shows a resolution of 0.19 Hz and 5.2 s of signal, and says how many points are in use while the capture fills

### Requirement: Multimeter panel
The panel SHALL offer the functions voltage, current and resistance, the DC, AC or total value of the first two, the source, the sample rate and the bandwidth.

#### Scenario: Function changed during a run
- **WHEN** the user changes from voltage to resistance during a run
- **THEN** the panel shows ohms without restarting the simulation

#### Scenario: No valid resistance
- **WHEN** the reading is over range or the circuit is powered
- **THEN** the panel says which of both it is and shows no number
