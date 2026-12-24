# Spec Delta

## ADDED Requirements

### Requirement: Overloads of a run
The session SHALL return the overloads of the current run: the component, the name and quantity of the limit, its maximum, the highest value and the time when it was first exceeded. They SHALL stay after the overload ends, and the run SHALL continue.

#### Scenario: Overloaded resistor
- **WHEN** a resistor of 100 Ohm and 0.125 W is fed with 5 V for 5 s
- **THEN** the session returns one overload of its power, with a value between 0.24 W and 0.26 W, and the state is running

#### Scenario: Overload that ended
- **WHEN** a coil without a diode exceeds the voltage of its MOSFET once and the run continues for 1 s
- **THEN** the overload is still returned

#### Scenario: Astable above its limit
- **WHEN** an astable with two NPN transistors runs at 9 V
- **THEN** the emitter-base voltage of both is returned as an overload

#### Scenario: Astable inside its limits
- **WHEN** the same astable runs at 5 V
- **THEN** there are no overloads

#### Scenario: Stopped run
- **WHEN** the run is stopped
- **THEN** its overloads are still returned

#### Scenario: New run
- **WHEN** a simulation is started after a run with overloads
- **THEN** there are no overloads

### Requirement: Overload event
The session SHALL notify its subscribers when an overload appears or its highest value grows.

#### Scenario: Event of an overload
- **WHEN** a limit is exceeded during a run
- **THEN** a subscriber receives the event and finds the overload in its query

#### Scenario: Run without overloads
- **WHEN** every component stays inside its limits
- **THEN** that event is not published
