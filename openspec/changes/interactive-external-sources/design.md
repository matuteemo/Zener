# Design

## Context

* `zener-spice-worker` (`TASK-003`, `TASK-004`) reads a netlist, runs it with a synchronous `run` in `modules/sim/src/worker/SpiceWorkerEngine.cpp` and writes every vector of the single analysis to CSV. `RunWorker.cpp` accepts exactly `--netlist <file> --output <file.csv>`.
* `sharedspice.h` 45.2 declares `GetVSRCData` and `GetISRCData` as `int(double* value, double time, char* name, int ident, void* userData)`, registered with `ngSpice_Init_Sync(vsrc, isrc, sync, &ident, userData)`.
* A scratch probe against the system `libngspice` 45.2 showed: sources written `VSW ctl 0 dc 0 external` and `IPOT 0 pot dc 0 external` both reach their callback; the name arrives as the lowercased instance name (`vsw`, `ipot`); `GetSyncData` may be `nullptr`; with `run` the callbacks run on the calling thread.
* The same probe ran the circuit of D6 with constant control values. At the end of a 5 ms hold it gave 1.0007 mA and 2.2471 V at wiper 0.5, and 12.651 mA and 4.9648 V at wiper 1.0. Both are within 0.1 % of the `TASK-005` expected values.

## Goals / Non-Goals

**Goals:**
* The value of every external source is a pure function of simulated time and the published inputs. Rejected timesteps, which make `ngspice` ask again for an earlier time, then see the same values.
* The registry is safe for one writer thread and one reader thread, so `TASK-006` can write from its control thread without changing it.

**Non-Goals:**
* Timestep control with `GetSyncData`, such as forcing a timepoint at ramp corners.
* Writing inputs from another thread at runtime. That needs the control channel of `TASK-006`; here the only concurrent use is the registry unit test.

## Decisions

**D1. Callback registration.** `simulate` calls `ngSpice_Init`, then `ngSpice_Init_Sync(onVoltage, onCurrent, nullptr, &ident, &inputs)`, then `ngSpice_Circ`. Both callbacks share one function. It first publishes the schedule entries that are now due (D4), then writes the registry value of the named source at the requested time. A source the registry does not know gets 0. The worker never calls `bg_halt`, `alter` or `bg_resume`.

**D2. `ExternalSourceRegistry`: one seqlock per source.** The header is `src/worker/ExternalSourceRegistry.hpp`. It is header-only, includes no `ngspice` header and depends only on the standard library.
* The registry is built before the run with a fixed list of source names, the lowercased sources of the schedule. Lookup is a linear scan of the names; there are only a few inputs and no allocation happens during the run.
* Each slot holds a ramp `{start, from, to}` and a sequence counter. Every field is a `std::atomic` (`uint32_t` and `double`), and a `static_assert` checks that each one `is_always_lock_free`.
* Every load and store uses the default `seq_cst` order on the atomic fields themselves, with no standalone `atomic_thread_fence`. `tsan` does not model standalone fences, so a fence-based seqlock could report false races.
* `publish(source, start, target)` is the single-writer operation. It sets `from` to the slot's value at `start` and `to` to `target`, with the counter odd during the write.
* `valueAt(source, time)` is the reader operation. It retries until it reads an even counter that did not change during the read, then evaluates the ramp: `from` up to `start`, `to` from `start + 10 µs` on, linear in between.
* `snapshot(source)` returns a consistent ramp, so the tests can check that no read is torn.
* Every slot starts as a constant 0 V or 0 A.
* Alternatives rejected:
  * A mutex: it would contend inside the `ngspice` inner loop, which the `TASK-005` audit checklist forbids.
  * `std::atomic<Ramp>`: a 24-byte struct is not lock-free with g++, because `libatomic` falls back to locks.
  * A single `std::atomic<double>` target with the ramp state on the reader side: a ramp would start at whichever timepoint first sees the change. Values would then depend on the timepoints `ngspice` visits, and rejected steps would break them.

**D3. Ramp semantics.** Each change is a linear ramp of 10 µs that starts at the time stamped on the change, not when a callback first sees it. A change at time 0 sets the initial value directly, without a ramp, so the operating point at `t = 0` already uses it. Before `start`, the value is `from`. This equals the earlier history only when the previous change of that source has finished at every time `ngspice` can still ask for.
* Playback publishes a change as soon as a trial timepoint passes it (D4). A rejected trial can then be retried up to one maximum step earlier.
* Values are therefore a pure function of time only when changes of one source are at least the ramp plus the maximum step apart.
* With the 10 µs maximum step of the `TASK-005` circuits, the schedule rejects two changes of one source less than 20 µs apart (D5).

**D4. Schedule playback.** The schedule is sorted by time once; a stable sort keeps file order for equal times. Before each read, the callback publishes, in order, every entry not yet published whose time is less than or equal to the requested time. Each one is stamped with its scheduled time. Publishing is idempotent and the cursor only moves forward, so a callback for an earlier time after a rejected step publishes nothing new. With D3, that callback reads the values that were valid at its time.

**D5. Schedule file and validation.** `--inputs` points to a JSON array of `{"source": string, "time": number, "value": number}`. It is parsed with `nlohmann-json` in `src/worker/InputSchedule.{hpp,cpp}`. The file is a trust boundary. The worker exits with code 1 and prints `zener-spice-worker: invalid input schedule: <reason>`, without writing a CSV, when:
* the file cannot be read or is not valid JSON, or is not an array of such objects;
* a `source` is empty, a `time` is negative or not finite, or a `value` is not finite;
* one source has two changes less than 20 µs apart (D3);
* after the run, a scheduled source was never requested by `ngspice`, which means the netlist does not declare it `external`. Each slot records the first read in a relaxed `std::atomic<bool>`.
Source names are lowercased on load to match the names `ngspice` passes. Sources declared `external` but missing from the schedule stay at 0.

**D6. Reference circuit** `tests/reference_circuits/switched_led_potentiometer.cir`:

| Element | Netlist | Purpose |
| :--- | :--- | :--- |
| Supply | `VSUP supply 0 5` | 5 V |
| Switch control | `VSW sw_ctl 0 dc 0 external` | `GetVSRCData` |
| Wiper control | `IPOT 0 pot_ctl dc 0 external`, `RPOT_CTL pot_ctl 0 1` | `GetISRCData`; 1 A into 1 Ω gives a control of 1 V |
| Switch | `BSW supply switched I=V(supply,switched)*(1e-9+(1-1e-9)*0.5*(1+tanh((V(sw_ctl)-0.5)/0.05)))` | `R_on` = 1 Ω, `R_off` = 1 GΩ |
| Potentiometer | `BTOP switched wiper I=V(switched,wiper)/max(1000*(1-V(pot_ctl)),1)`, `BBOT wiper 0 I=V(wiper)/max(1000*V(pot_ctl),1)` | 1 kΩ, each segment at least 1 Ω |
| Load | `CW wiper 0 100n`, `RLIM wiper anode 220`, `D1 anode led DLED`, `VLED led 0 0` | `vled#branch` is the LED current |

The circuit uses `.model DLED D(IS=1e-20 N=2 RS=2)` (`TASK-004`), `.temp 27` and `.tran 10u 25m 0 10u`. The wiper control as a current source is the proposed `GetISRCData` coverage. If `@developer` rejects it, `IPOT` and `RPOT_CTL` become `VPOT pot_ctl 0 dc 0 external` and the current callback stays untested until `TASK-006`.

**D7. Command line.** The usage becomes `zener-spice-worker --netlist <file> --output <file.csv> [--inputs <schedule.json>]`, so the parser accepts 4 or 6 arguments. `MissingArgumentsPrintUsage` and the other worker tests are unchanged.
* The schedule path is made absolute in `parseArguments`, like the other two paths, because `IsolatedHome` changes the working directory before the run.
* The schedule is loaded and validated before `IsolatedHome`.
* The overwrite guard also refuses an `--output` that is the schedule file. The invalid-schedule `TEST_P` covers this case.

**D8. Tests.** They are written first and run against the empty stubs of tasks 1.x until approval.
* `InteractiveExternalSourceTests.cpp`, a `ngspice`-labelled executable, reuses `WorkerProcess.hpp`. Each test writes its schedule into the fixture directory and runs the worker with `--inputs`.
  * **Stress.** The switch toggles every 1 ms from 1 to 20 ms. The wiper sweeps 0 → 1 → 0 in steps of 0.25 every 250 µs from 0 to 21 ms. The run must exit 0 with empty stderr, and the last `time` sample must equal `tstop` = 25 ms, which proves the run was not cut short.
  * **Hold schedule.** The open-switch and accuracy tests share one schedule:
    * at 0, switch open and wiper 1.0, the worst case for leakage;
    * at 5 ms, switch closed and wiper 0.0;
    * at 10 ms, wiper 0.5;
    * at 15 ms, wiper 1.0.
  * Samples are taken 50 µs before the end of each hold, with linear interpolation (`TASK-004`).
  * **Open switch.** `|vled#branch|` ≤ 1 µA at 4.95 ms.
  * **Accuracy.** At 9.95 ms, `|I|` ≤ 1 µA. At 14.95 ms, 1.001 mA and 2.247 V. At 19.95 ms, 12.65 mA and 4.965 V. Each value must be within 1 %.
  * **Invalid schedule.** A `TEST_P` runs one case per rule of D5. Each must give exit code 1, an `invalid input schedule` message and no CSV. One more case checks that `--output` naming the schedule file fails and leaves the file unchanged.
* Every `INSTANTIATE_TEST_SUITE_P` prefix contains `InteractiveExternalSource`, so the filter also matches the parameterized cases.
* `InteractiveExternalSourceRegistryTests.cpp`, an unlabelled executable linked only to `gtest`, includes `src/worker/` privately and runs under `tsan`.
  * **Concurrent use.** One writer thread publishes ramp `k` with `start = k · 20 µs` and `target = k` for 100 000 values of `k`. One reader thread takes snapshots at the same time. Every snapshot must satisfy `to = from + 1` and `start = to · 20 µs` (no torn read), and `to` must never decrease.
  * **Ramp shape.** Before, inside and after a ramp, the values match D3, including the change at time 0.
* `TASK-005`'s verification filter becomes `-R InteractiveExternalSource`, which matches both executables.

## Risks / Trade-offs

* [The 20 µs spacing rule assumes a maximum step of at most 10 µs] → It holds for the `TASK-005` circuits. `TASK-006` must derive the spacing from the netlist's maximum step, or keep the previous ramp in each slot, before it accepts `set_input` at runtime.
* [`ngspice` does not know the ramp corners, so a step can jump over a whole 10 µs ramp] → The maximum step of 10 µs bounds this to one step. If the stress test reports convergence trouble, the fallback is `GetSyncData` stepping to corners, which first needs a decision from `@developer`.
* [The seqlock reader can spin while the writer is mid-write] → The write is four atomic stores. In `TASK-005` the writer and reader share a thread, so no spin can happen.
* [`B`-source `max` and `tanh` keep their derivatives continuous only in part; `max` has a kink at 1 Ω] → The segment reaches 1 Ω only at the wiper ends, where the run then holds steady. The stress test sweeps through both ends.
* [The schedule format is temporary] → `TASK-006` replaces it with `set_input` writing into the same registry. Only the parser and the playback are thrown away.

## Migration Plan

None. The new option is optional, and runs without `--inputs` keep their current output.
