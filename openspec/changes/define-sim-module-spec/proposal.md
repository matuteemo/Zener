# Proposal

## Why

The mandatory simulation spike (`docs/Proposal.md` §3, `zener-sim`) is finished, but `openspec/specs/sim/spec.md` does not exist, so its behavior is only recorded in task cards and audits. The spike also left gaps that the spec must settle: *Real-time* mode has no chosen mechanism in the code, and live runs still have defects listed below.

## What Changes

**Ratified as the production base.** The spec turns the behavior delivered by `TASK-002` to `TASK-007`, `TASK-009` and `TASK-010` into requirements. This code is not rewritten.

**New or corrected behavior.** One branch and one pull request deliver the four tasks, with one commit for each task:

* **Initialization isolation (`TASK-011`).** The worker runs a `.spiceinit` found in the user's home directory. ngspice resolves that directory through the password database, so overriding `HOME` has no effect. The worker will block it.
* **Temporary directory (`TASK-011`).** The worker removes its directory right after ngspice starts, so a later `SIGKILL` leaves nothing behind.
* **Bounded memory and channel selection (`TASK-012`).** Live runs always use `.save none`. The client can name the channels it wants, so large circuits do not fill the ring.
* **Step after an input change (`TASK-013`).** The worker limits the timestep during the 10 us ramp of a `set_input`, in both modes. Today ngspice can cross the whole ramp in one step.
* **Real-time mode (`TASK-014`).** The client selects *Accurate* (default) or *Real-time* at start. *Real-time* caps the step adaptively and relaxes the tolerance. It is best effort: a saturated run still reports its slow motion.
* **BREAKING (internal):** the `start` message gains `channels` and `mode`, and the protocol version becomes 2. `TASK-012` adds both fields. Client and worker ship together, so there is no compatibility layer.

**Out of scope:**

* `.dc` and `.ac` sweeps, XSPICE and any other Phase 2 feature.
* Changing the mode or the channel selection of a running simulation; both need a new run.
* The `SimStream` IR and the `sim_ipc` to `contracts` link (design D8).
* Exposing the mode and the channel selection through `ISimulator` and `session`. The adapter `SpiceSimulator` keeps *Accurate* mode with every channel; `TASK-023` decides what the graph selects.
* UI and MCP integration, the netlist compiler, and Windows or macOS support.
* The `bg_halt`/`alter`/`bg_resume` fallback.

## Capabilities

### New Capabilities

- `sim`: isolated SPICE simulation, covering batch runs, live interactive runs, the client that supervises them, and the `sim_ipc` protocol between both processes.

### Modified Capabilities

None.

## Impact

* **Code:** `modules/sim/` only: `src/worker/`, `src/client/`, `src/ipc/` and the public headers of `sim` and `sim_ipc`.
* **Public API:** the `SimClient` constructor gains the channel list and the mode as trailing parameters with defaults, so current callers still compile.
* **Existing tests that must change:** `ControlProtocolTests` contains literal `start` messages with `"version":1`. They move to version 2 and the new fields. `WallClockMeasurementTests` only recorded memory and now asserts the limit. `@developer` authorized the edits of existing tests that this change needs on 2026-12-22.
* **Backlog:** `TASK-011` to `TASK-014` are new cards. They are on the Sprint 01b board.
* **Freeze:** the spec reaches `openspec/specs/sim/spec.md` when the change is archived, after all four tasks are done.
* **Measurements:** every task records its figures before and after the change (design, "Measurements of this change").
* **Dependencies:** none added.
