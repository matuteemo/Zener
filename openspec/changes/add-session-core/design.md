# Design

## Context

See `proposal.md` for the motivation. The constraints that shape the approach:

* `SimClient` starts a run in its constructor and is polled. It has no callbacks, and it is not thread-safe.
* A probe ran the netlist that D5 describes on the current worker, built with `headless`:

| Measurement | Result |
| :--- | :--- |
| LED current with the switch open / closed | 11 nA / 12.75 mA |
| Speed with `.tran 20u 1e6 0 20u` | 100 % of real time |
| Worker memory after 9 s, with and without `.save none` | 12 MB, constant / 44 MB, growing |
| `SimClient` constructor / first sample | 0.2 ms / 17 ms, at a poll every 16 ms |
| `SimClient::stop()` | 1 to 2 ms |
| Input changed while paused | Applied on resume |
| State after `pause()` | `SimClient` reports running until a later poll, about 0.4 ms |

* Tests: three presets (`headless`, `asan`, `tsan`) run without Qt, and `tsan` excludes tests that use ngspice.

## Goals / Non-Goals

**Goals:**
* A `session` interface that `@antigravity` can design against before it is implemented.
* `session` logic testable without ngspice, so it also runs under `tsan`.

**Non-Goals:**
* Threads, executors or snapshots in `session`.
* A general JSON Schema compiler. The generator supports only what the three schemas use.

## Module Dependencies

```mermaid
flowchart TD
    UI["ui (separate change)"] --> SES["session"]
    SES --> SCH["schematic"]
    SES --> LIB["library"]
    SES --> SIM["sim"]
    SCH --> CON["contracts"]
    LIB --> CON
    SIM --> CON
    SIM --> IPC["sim_ipc"]
    GEN["tools/ generator"] --> CON
    JSON["specs/schemas/"] --> GEN
```

## Decisions

**D1. Three schemas.** `commands.json`, `circuit.json` and `component.json`. The simulation query returns a plain struct of `session`, because it never leaves the process in this slice.
* `docs/Proposal.md` also names `SimStream`. It stays in `sim_ipc`, as D8 of `define-sim-module-spec` decided.

**D2. Generator in Python, standard library only.** `tools/generate_contracts.py` reads the schemas and writes one header and one source file into the build tree. It supports objects, arrays, strings, integers, numbers, booleans, enums of integers, the `uuid` format, `$ref` to local definitions, optional fields, maps of numbers and one tagged union for commands, whose `type` is a `const`. It stops with an error on anything else, so an unsupported keyword is never ignored.
* The schemas use JSON Schema Draft-07 (`definitions`), the version that `json-schema-validator` supports.
* Structs are plain C++ with `operator==`. Commands are a `std::variant`.
* A definition that several schemas need, such as `Point`, is repeated in each one and generates a single struct. The generator fails if two definitions with the same name differ. Alternative rejected: a fourth schema for shared definitions, because the validator would need a loader for references between files.
* The interface reads and writes JSON text, so `nlohmann-json` stays private to the module. An invalid value throws `InvalidFormat`, whose message names the field. `readCommands` reads an array of commands, the format of the sample circuit (D10).
* Writing applies the same rules as reading, so a value that the schema forbids, such as NaN, is never written. An integer that does not fit in `int64_t` is rejected, because `nlohmann-json` would wrap it without an error.
* Alternative rejected: a C++ generator. It would have to be built before the project and needs a JSON library at that stage.
* Alternative rejected: quicktype or similar. It adds a Node dependency and does not reject unknown fields.
* The conformance test uses `json-schema-validator`, not the generator, so an error in the generator cannot hide itself.

**D3. Commands.** The `type` field selects the command.

| Command | Fields |
| :--- | :--- |
| `place_component` | `id`, `reference`, `library_id`, `position {x, y}`, `rotation`, `parameters` |
| `add_wire` | `id`, `points` |
| `start_simulation`, `pause_simulation`, `resume_simulation`, `stop_simulation` | none |
| `set_switch` | `component_id`, `closed` |

* `set_switch` is specific on purpose. A generic control command would need its own validation per component kind, and potentiometers are not in this slice.

**D4. Component descriptors.** The simulation model is a list of SPICE lines with placeholders: `{ref}`, `{pin.anode}`, `{param.resistance}`. Internal nodes and elements are written with the reference, as in `{ref}_k`.
* A switch declares `control`: the name of its external source. A light declares `light`: the source that measures its current, and its nominal current.
* One function of `contracts` replaces the placeholders of a text and asks its caller for each value. `library` uses it to validate, `schematic` to write the netlist and `session` to name the sources of `control` and `light`, so all three follow the same rules. Alternative rejected: one parser per module, because `library` and `schematic` cannot share code and their rules could diverge.
* The switch reuses the smooth behavioral switch already validated in `switched_led_potentiometer.cir`. The LED reuses its diode model, declared once per LED with a name that includes `{ref}`, because ngspice accepts repeated model names without an error.
* The current source of a light is oriented so that forward current is positive. ngspice reports names in lower case, so channels and inputs are looked up in lower case.
* Parameters are numbers and references are alphanumeric, so no user text can add a line to the netlist.
* Rejecting unknown placeholders at load time means a broken descriptor fails when the application opens, not when the user presses *Play*. The same check covers `control` and the source of `light`.
* Loading also rejects repeated pin names, which make a placeholder ambiguous, and a nominal current that is not above zero, which can give a brightness of NaN.
* The library reads the `*.json` files of one directory, without subdirectories. An invalid descriptor throws `InvalidFormat` with the file name. A missing directory throws the standard filesystem error, which already names the path.
* Default values: 5 V for `dc_source`, 1000 ohm for `resistor` and a nominal current of 20 mA for `led`.

**D5. Netlist.** Title, `.save none`, the lines of each component in reference order, `.tran 20u 1e6 0 20u` and `.end`. Nets are numbered in that same order, and ground is `0`.
* The compiler recognizes a ground by the library identifier `ground`, which is reserved. Alternative rejected: a field in `component.json`, because this slice has a single ground symbol.
* 1e6 s is about 11 days. It stands for "no end", because `.tran` needs a stop time.
* The 20 us maximum step fulfils D7 of `define-sim-module-spec` for *Accurate* mode. The 100 us value waits for the mode selector.
* `.save none` is written here although `TASK-012` will make the worker enforce it. Both can coexist, and this sprint then does not depend on Sprint 01b.

**D6. Connectivity.** Pins and wire points are integers and segments are horizontal or vertical, so "lies on" is a comparison of integers, with no tolerance and no risk of overflow. Nets are recomputed from scratch on each compilation.
* A wire connects at all its points, not only at its ends. Splitting a wire at a corner then never changes the circuit, and segments that overlap always connect. Alternative rejected: connecting only at the ends, because two overlapping wires would look like one and be two nets.
* Adding the offset of a pin to the position of its component can overflow, so a placement whose pins do not fit in `int64_t` is rejected.
* A net with a single pin is an error, even with a wire on that pin. ngspice simulates it without a warning, so the user would only see an LED that does not light.
* `schematic` offers the net of each pin and wire in its public interface. The compiler, the wiring window (D14) and the `nets()` query of `session` use the same function.
* The result is `CircuitNets`, a struct of `contracts` written by hand, because `ui` needs it and cannot link `schematic`. It has no schema: nets are derived from the circuit and are never saved. `TASK-021` moves there the struct that `TASK-018` left in `schematic`.
* An incremental graph belongs to the sprint that adds editing and ERC.

**D7. `ISimulator` in `contracts`, implemented in `sim`.** The port covers one run: start with a netlist, pause, resume, stop, set an input, advance, and read the state, speed, error, latest value of a channel by name and latest current of a voltage source. `SpiceSimulator` adapts `SimClient`.
* The adapter reports the state that was requested, not the one that `SimClient` last polled: a pause is visible, with speed 0, as soon as the command returns. A failure of the client always wins.
* A run that reaches the end of its `.tran` is reported as stopped, and a new one can start.
* If the worker cannot be launched, `start` throws `std::system_error` and the adapter keeps its previous state. `session` turns it into `simulator_unavailable`.
* `SpiceSimulator` offers `workerPid()` outside the port, as `SimClient` does, so the tests can kill or suspend the worker. Alternative rejected: searching for the child process in `/proc`, which is more fragile.
* `latestCurrent(source)` receives the name of the source in the netlist, such as the `light` source of a descriptor. Only the adapter knows that ngspice publishes it as `<source>#branch`. Alternatives rejected: adding the suffix in `session` or in the descriptors, because both would then depend on a naming rule of ngspice.
* `session` receives the port, so its tests use a fake.
* `sim` links `contracts`; `sim_ipc` and the worker do not. This follows D8 of `define-sim-module-spec`.
* `TASK-012` changes the `SimClient` constructor with default values, so the adapter keeps compiling.

**D8. The UI drives the session.** `session` creates no threads. The caller invokes `advance()` once per frame (about 60 Hz); it drains the samples, updates readings and publishes events. All calls come from one thread, which is the writer thread of `AGENTS.md` §3.6.
* `IExecutor` is not needed until another thread produces commands, which first happens with the session server.
* If the UI stalls, the ring drops samples and the next `advance()` catches up. Readings use only the latest value.

**D9. Stop waits 100 ms at most.** `SpiceSimulator` calls `SimClient::stop()` with that limit before it destroys the client, whose destructor could wait 1 s. The client kills a worker that does not answer. A normal stop takes 2 ms, so the user does not notice it. A stop requested by the user always ends in the stopped state with an empty error, even if the worker had to be killed or the run had already failed.
* The destructor of `SpiceSimulator` calls `stop()`, so the limit holds however the object ends and a healthy worker exits without writing an error. `session` needs no code for it.
* Alternative rejected: stopping on another thread. It adds an intermediate state to the interface for a case that only happens with a hung worker.

**D10. Sample circuit as commands.** `assets/sample_projects/switched_led.json` is an array of commands. The application replays it, so it exercises the same path as the future editor and no project format is fixed yet.
* `apps/zener` will read the files and pass their content or directory. `session` and `library` do not search for assets.

**D11. Qt through a manifest feature.** `vcpkg.json` gains a `ui` feature with `qtbase` and these features, without the defaults: `widgets`, `opengl`, `egl`, `wayland`, `xcb`, `xcb-xlib`, `fontconfig`, `harfbuzz`, `png` and `pcre2`. The `debug` and `release` presets enable it together with a CMake option, `ZENER_ENABLE_UI`.
* `egl` is required because the vcpkg recipe disables EGL without it, and `QOpenGLWidget` needs EGL on Wayland. `harfbuzz`, `png` and `pcre2` cover text shaping, images and regular expressions; adding them later would compile Qt again.
* `qtbase` is pinned to the version of the current baseline, so no other dependency moves.
* vcpkg links Qt statically on Linux, and Qt then links only the `xcb` platform plugin by default. Each executable imports the other plugin it needs with `qt_import_plugins`: `offscreen` for the startup test, `wayland` for the OpenGL test and for `apps/zener`.
* Two smoke tests, because in Qt 6.11.2 `offscreen` gets OpenGL only through an X server and otherwise shows the window without a context:
  * Startup, on `offscreen`: Qt links, has the pinned version and shows a window without a display.
  * OpenGL, on the Wayland session of the developer: a `QOpenGLWidget` has a valid context. It carries the label `display`, so a machine without a session can exclude it.
* The commit gate runs only `headless`, so it does not see these tests. Until that changes, the `debug` suite is run by hand before each commit that touches the UI or its build.
* Alternative rejected: Qt from Ubuntu (6.10.2). It avoids the compilation, but `AGENTS.md` §4 requires vcpkg.

**D12. Geometry.** The `x` axis points right and the `y` axis points down. Rotation is clockwise: 90 degrees turns `(x, y)` into `(-y, x)`, as `QPainter::rotate` does, so drawing and connectivity cannot diverge. The grid pitch is 2 540 000 nm. Pin offsets without rotation, in nm:

| Component | Pins |
| :--- | :--- |
| `resistor`, `switch` | `1` at (-5080000, 0), `2` at (5080000, 0) |
| `led` | `anode` at (-5080000, 0), `cathode` at (5080000, 0) |
| `dc_source` | `positive` at (0, -5080000), `negative` at (0, 5080000) |
| `ground` | `gnd` at (0, 0) |

* The grid is a convention of the descriptors and the sample circuit. The model does not reject coordinates outside it.
* The command schema accepts only the rotations 0, 90, 180 and 270, so any other value fails when the command is read. A command built in memory does not go through that reading, so `schematic` checks it with `contracts::toJson`, which applies the same rules.

**D13. Encapsulation of `session`.** It links `contracts` as `PUBLIC` and `schematic`, `library` and `sim` as `PRIVATE`. Its public header names only its own types and those of `contracts`, so `zener-ui` does not compile if it includes a domain module. `apps/zener` links `library` and `sim` to build the objects that `Session` receives.

**D14. Wiring window.** A Qt window lets `@developer` draw components and wires by hand before `session` exists. It is the first piece of the graphical interface, not a prototype to throw away.
* The canvas is a widget of `modules/ui`. It receives a `contracts::Circuit` and its `contracts::CircuitNets`, and emits `contracts::Command` values. It links `contracts` and Qt, never `schematic` or `library`.
* Agreed with `@antigravity` in `docs/sync/019`: target `ui`, namespace `zener::ui`, and class `SchematicCanvas`, a `QOpenGLWidget` that draws with `QPainter`. The drawing accepts any `QPainter`, so the tests paint on an image and do not need OpenGL, which `offscreen` lacks (D11). The module is built only with `ZENER_ENABLE_UI`.
* The canvas draws the symbols of the five components itself, because descriptors have no graphics yet. It also chooses the UUID and the reference of each new element.
* Colors are muted, never neon. Their final values belong to `@antigravity`.
* `tests/manual/wiring_window` is a small program that joins the canvas with `Schematic`, the compiler and the shipped library. It is built only with `ZENER_ENABLE_UI` and is not part of the product. `zener` will connect the same canvas to `ISession`.
* Clicks snap to the grid of D12 and wires are always horizontal or vertical. Each net has its own color, and a panel shows the netlist or the error of the compiler.
* `zener` keeps the color of each net, by `@developer` decision of 2026-12-22, so `ISession` has the query `nets()`.
* Zoom, panning, selection and one color per net without repetition were added on 2026-12-22, after `@developer` tried the window. The first eight nets use a fixed palette and the rest get computed colors, which become hard to tell apart as the circuit grows.
* A click acts when the button is released, so the canvas can tell it from a drag.
* Moving, deleting and editing parameters need new commands. They belong to `TASK-022`, in the change `add-circuit-editing`.
* `@claude` writes it on `@developer` order. The final look belongs to `@antigravity`.
* Alternative rejected: a console program that reads JSON. It is smaller, but it does not advance the interface that the user will consume.

**D15. Commands by simulation state.** Accepted by `@developer` on 2026-12-22. An accepted control command always has an effect, so a stop without a run is rejected, as a pause is.

| Command | stopped | running | paused | failed |
| :--- | :--- | :--- | :--- | :--- |
| `start_simulation` | accepted | `simulation_active` | `simulation_active` | accepted |
| `pause_simulation` | `simulation_not_running` | accepted | `simulation_not_running` | `simulation_not_running` |
| `resume_simulation` | `simulation_not_paused` | `simulation_not_paused` | accepted | `simulation_not_paused` |
| `stop_simulation` | `simulation_not_running` | accepted | accepted | accepted, clears the error |
| Commands that edit the circuit | accepted | `simulation_active` | `simulation_active` | accepted |
| `set_switch` | accepted | accepted | accepted | accepted |

* Alternative rejected: accepting a stop without a run, with no effect. It is more forgiving with a double click, but it hides an error of the caller.
* A command that leaves everything as it was, such as closing a closed switch or moving by zero, is accepted and publishes no event.
* A command can discover that the worker died. It is accepted, because the state allowed it, and the event reports the failed state.
* A subscriber can end its subscription while it handles an event, and a `Subscription` can outlive the session. Both are easy to reach from Qt.

**D16. Errors of editing and shared text comparison.** Accepted by `@developer` on 2026-12-22, with the changes to `schematic`, `contracts` and `sim` that they need.
* `schematic` throws `UnknownElement`, derived from `InvalidCircuit`, when a command names an element that does not exist. Without it, `session` could only tell the causes apart by the text of the message. Existing callers and tests stay valid. Alternative rejected: `session` looks for each UUID first, which repeats a check of `schematic`.

| Command | Unknown UUID | Any other rejection by `schematic` |
| :--- | :--- | :--- |
| `place_component` | does not apply | `invalid_component` |
| `add_wire` | does not apply | `invalid_wire` |
| `set_parameters` | `unknown_element` | `invalid_component` |
| `move_elements`, `delete_elements` | `unknown_element` | `invalid_circuit` |
| `set_switch` | `unknown_component` | does not apply |

* The comparison without letter case moves to `contracts`, because `schematic` and `sim` each have a copy and `session` would add a third one. It is a refactor without changes of behavior.

**D17. Measured checks.** `@developer` asked on 2026-12-22 to measure whether D15 and D16 are right. A probe ran the existing modules and the real worker, built with `headless`, without `session`:

| Question | Result |
| :--- | :--- |
| Does the text of `InvalidCircuit` mix causes? | Yes: an unknown UUID, a value below zero and a movement out of range throw the same type |
| Does a command discover a dead worker? | 20 of 20, if the worker died 20 ms before; the state is failed at once, in 0.2 ms at most |
| And if it dies just before the pause? | 0 of 20 at once; 20 of 20 failed within 2.2 ms of polling every 1 ms |
| Sample circuit with 220 ohm, switch open / closed | 11 nA / 12.745 mA, a brightness of 0.637 |
| The same with the default 1000 ohm | 2.9 mA, a brightness of 0.146, so the sample must set 220 ohm |
| Switch closed right after the start | LED lit after 4.3 ms, 5.5 ms at most, in 20 runs |
| Stop with a suspended worker | 102 ms, 103 ms at most, in 20 runs |
| `advance()` of the simulator every 16 ms | 0.28 ms, 0.81 ms at most, in 200 calls |
| Comparing the circuit before and after a command, with 1000 components | 0.15 ms |
| `findNets` with 5 / 100 / 1000 components | 0.002 / 0.37 / 5.3 ms |

* `nets()` is queried when the circuit changes, not once per frame, because it can take a third of a frame with 1000 components.
* Task 7.4 repeats the measurements through `Session`. Proposed limits, which `@developer` can change when approving the tests:

| Decision | It is right if | If not |
| :--- | :--- | :--- |
| Closed switches are sent after the start | The LED lights within 16 ms, one frame | Write the position in the netlist |
| No event without a change | The comparison takes less than 1 ms with 1000 components | Let `schematic` report whether it changed something |
| A dead worker is reported by an event | One failed event, in the command or in a later `advance()`, in 20 of 20 runs | Reject the command with `simulator_unavailable` |
| `session` runs on the thread of the interface | `advance()` takes less than 2 ms at the 99th percentile | Review D8 |
| Shared comparison and `UnknownElement` | The approved tests of `schematic` and `sim` pass unchanged | Undo the refactor |

Task 7.4 repeated them on 2026-12-22 through `Session`, with the sample circuit, the real worker and the optimized `headless` build. Every limit is met, so the decisions stay:

| Decision | Limit | Result through `Session` |
| :--- | :--- | :--- |
| Closed switches are sent after the start | 16 ms | Lit after 3.3 ms, 5.5 ms at most, in 100 runs polled every 1 ms |
| No event without a change | 1 ms | 0.15 ms, 0.19 ms at most, with 1000 components; 200 commands without effect published nothing |
| A dead worker is reported by an event | 20 of 20 | One failed event in 20 of 20 runs in each of four cases: a pause 20 ms after the death, a pause at once, `set_switch` at once and only `advance()` |
| `session` runs on the thread of the interface | 2 ms at p99 | `advance()` takes 0.21 ms, 0.54 ms at p99 and 0.72 ms at most, in 1000 calls |
| Shared comparison and `UnknownElement` | Unchanged tests | The approved tests of `schematic` and `sim` pass unchanged |

* With a timer of 16 ms the LED is already lit at the first tick in 100 of 100 runs, 16.6 ms after the start at most, because nothing is read before that tick.
* A command sent just after the worker dies is accepted, and the failed event arrives in the next `advance()` calls, 1.3 ms after the death at most when polled every 1 ms. With the timer of the interface it depends on the next tick.
* Stopping a suspended worker blocks the thread for 102 ms, 103 ms at most, in 20 runs, about six frames. The limit of the test is 250 ms.
* With 1000 components a whole edit command takes 0.4 ms and `simulation()` 0.18 ms, so it can be queried once per frame.
* Rejecting a stop without a run cannot be measured here. `@developer` judges it when the interface has its buttons (`TASK-023`).

## Session Interface

This is the part that `@antigravity` reviews. Names can still change in that review.

```cpp
class ISession {
public:
    virtual ~ISession() = default;

    virtual CommandResult execute(const contracts::Command& command) = 0;
    virtual void advance() = 0;

    virtual contracts::Circuit circuit() const = 0;
    virtual contracts::CircuitNets nets() const = 0;
    virtual SimulationView simulation() const = 0;

    [[nodiscard]] virtual Subscription subscribe(std::function<void(const Event&)> listener) = 0;
};
```

* `Session` implements `ISession` and receives an `IComponentResolver` and an `ISimulator`. `zener-ui` depends on `ISession`, so its tests use a mock.
* `CommandResult` has `ok()`, `code` and `message`.
* `Circuit` holds components (`id`, `library_id`, `reference`, `position`, `rotation`, `parameters`, and `pins` with `name` and final `position`) and wires (`id`, `points`).
* `CircuitNets` holds the net number of each pin, in the order of the components and pins of `Circuit`, and of each wire. Two elements are connected when their numbers are equal.
* `zener-ui` calls `advance()` from a timer of about 16 ms, not while painting, because a minimized window may stop painting.
* `SimulationView` holds the state (`contracts::SimulationState`), the speed, the last error, and two maps by component id: `switchClosed` and `brightness`.
* `Event` is `CircuitChanged`, `SimulationStateChanged` or `SwitchChanged`. It says what changed; the data comes from the queries.
* `Subscription` ends when it is destroyed.

Error codes: `invalid_component`, `invalid_wire`, `unknown_component`, `unknown_element`, `not_a_switch`, `invalid_circuit`, `simulation_active`, `simulation_not_running`, `simulation_not_paused` and `simulator_unavailable`.

## Traceability

Final suites, checked on 2026-12-22 with task 8.2. Each of the 110 scenarios has a test.

| Capability | Scenarios | Test suites |
| :--- | :--- | :--- |
| `contracts` | 15 | `ContractsConformanceTests`, `ContractsCommandConformanceTests`, `ContractsJsonTests`, `ContractsCommandRoundTripTests`, `ContractsCoordinateTests`, `ContractsRotationTests`, `ContractsRejectionTests`, `ContractsNonFiniteTests`, `ContractsPlaceholderTests` |
| `library` | 12 | `ComponentLibraryTests`, `InvalidComponentLibraryTests`, `ShippedComponentLibraryTests`, `DefaultsOfShippedComponentLibraryTests`, `LightOutputTests` |
| `schematic` | 22 | `SchematicTests`, `RotatedSchematicTests`, `RejectedPlacementSchematicTests`, `RejectedWireSchematicTests`, `ConnectivityTests`, `JoinedWiresConnectivityTests`, `SeparateWiresConnectivityTests`, `NetlistCompilerTests`, `ParameterNetlistCompilerTests` |
| `session` | 29 | `SessionTests`, `RejectedCommandSessionTests`, `CommandByStateSessionTests`, `EventsOfACommandSessionTests` and `LitLedSessionTests` (fake simulator); `LiveCircuitTests` (label `ngspice`, real worker) |
| `ui`, wiring canvas (D14) | 32 | `WiringCanvasTests`, `WiringCanvasRotationTests`, `WiringCanvasReferenceTests`, `WiringCanvasDrawingTests`, `WiringCanvasJunctionTests`, `WiringCanvasSelectionTests`, `WiringCanvasBoxTests`, `WiringCanvasViewTests` (Qt on `offscreen`, only `debug` and `release`) |
| `sim` adapter (D7, D9) | its part of `session` | `SpiceSimulatorTests` (label `ngspice`) |

Two scenarios are tested by the suite of another capability:
* `Replay` of `contracts`: `SchematicTests.SameCommandsGiveIdenticalSerializedCircuits`, because `schematic` applies the commands.
* `Sample circuit` of `schematic`: `LiveCircuitTests.LedCurrentOfTheSampleIsTheExpectedOne`, because it needs the real worker.

One condition has no direct check: `Restart` of `session` says that the run starts from time zero, but `ISimulator` does not give the simulated time. The tests check that a new start clears the error and the previous values.

The suites of moving, deleting and editing belong to the change `add-circuit-editing`.

## Risks / Trade-offs

* [Qt does not build, or takes too long, with vcpkg] → It is the first task. If it fails, `@developer` decides before the UI starts; the rest of this change does not depend on Qt.
* [The interface does not fit the UI] → `@antigravity` reviews it before `@developer` approves this proposal.
* [The generator grows into a project of its own] → It rejects what it does not support, and each new keyword needs a schema that uses it.
* [A suspended worker with a full control socket can block a command for up to 2 s, the send limit of `SimClient`] → Only stop has a guaranteed limit. The messages are tiny, so the socket does not fill in normal use.
* [`{ref}` descriptors allow any SPICE line] → Only the library shipped with Zener is loaded. Importing third-party components is Phase 2 and needs its own validation.
