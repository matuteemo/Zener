# Proposal

## Why

The Sprint 01 spike must prove that circuit inputs can change live during one running `.tran` without halting `ngspice` (`docs/Proposal.md` §3, `AGENTS.md` §3.7). `docs/backlog/tasks/TASK-005-interactive-external-sources.md` covers that proof, and `TASK-006` (`set_input` over `sim_ipc`) and `TASK-008` (the `sim` spec) depend on its results. The worker today runs a fixed netlist and has no way to change an input while the simulation runs.

## What Changes

* `zener-spice-worker` registers the `ngspice` external-source callbacks (`GetVSRCData`, `GetISRCData`) through `ngSpice_Init_Sync`. Sources declared `external` in the netlist take their value from Zener on every timepoint. The worker never calls `bg_halt`, `alter` or `bg_resume`.
* A header-only, lock-free `ExternalSourceRegistry` holds the current ramp of each named source. It has no `ngspice` include. `TASK-005` writes to it from the schedule; `TASK-006` will write to it from `set_input`.
* New optional worker option `--inputs <schedule.json>`. It lists changes as source name, simulated time and value, and each change is a linear ramp of 10 µs. The worker rejects an invalid schedule with exit code 1 and a message. Runs without `--inputs` behave as before, so existing worker tests stay valid.
* New reference circuit `tests/reference_circuits/switched_led_potentiometer.cir`: 5 V supply, smooth switch, 1 kΩ potentiometer, 100 nF from wiper to ground, 220 Ω resistor and the `DLED` model from `TASK-004`. The switch and the potentiometer are B-sources driven by external control sources.
* New tests: worker stress and accuracy tests (label `ngspice`) and a concurrent registry test that runs under `tsan`.

## Capabilities

### New Capabilities

None. The change sets `skip_specs: true` in its `.openspec.yaml` by `@developer` decision on 2026-12-10. It adds worker behavior, but `openspec/specs/sim/spec.md` is written once for the whole spike by `TASK-008` (`define-sim-module-spec`), which turns the requirements of this change into spec requirements traced to these tests.

### Modified Capabilities

None.

## Impact

* **Code:** `modules/sim/src/worker/` (`SpiceWorkerEngine.cpp`, `RunWorker.cpp`, new registry, schedule and ramp files), `modules/sim/CMakeLists.txt`.
* **Tests:** `modules/sim/tests/InteractiveExternalSourceTests.cpp` and `tests/reference_circuits/switched_led_potentiometer.cir`, as listed in `TASK-005`.
* **Deviation from the TASK-005 target files:** the concurrent registry test goes into a second file and executable, `modules/sim/tests/InteractiveExternalSourceRegistryTests.cpp`. `zener_add_gtest` applies labels to a whole executable, and the `tsan` preset excludes the `ngspice` label, so a registry test inside the worker test executable would never run under `tsan`. The `TASK-005` verification filter therefore changes from `-R InteractiveExternalSourceTests` to `-R InteractiveExternalSource`, which matches both executables. Once `@developer` approves this proposal, the task file will be updated to match (task 5.3).
* **Decision for `@developer` approval (`GetISRCData` coverage):** the task's circuit has only voltage inputs, so `GetISRCData` would be untested. Proposed: the potentiometer control is an external current source into 1 Ω, so the accuracy tests also cover the current callback. The alternative is to wire `GetISRCData` now and test it in `TASK-006`.
* **Dependencies:** no new dependency. `sim_worker` links `nlohmann-json`, already pinned in `vcpkg.json` and approved in `bootstrap-headless-build`.
* **No JSON Schema:** by `@developer` decision on 2026-12-10, the schedule file is a spike and test input, not a command, IR or project format, so it gets no schema in `specs/schemas/`. `TASK-006` replaces it with `set_input`.
* **Out of scope:** the shared-memory transport and control channel (`TASK-006`, `TASK-009`), wall-clock pacing (`TASK-007`), the `bg_halt`/`alter`/`bg_resume` fallback, `SendData` live capture, the `sim` spec (`TASK-008`), and any `session`, UI or MCP integration.
