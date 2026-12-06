# Design

## Context

* Nothing is built yet: the repository has no `CMakeLists.txt`, `modules/` or `apps/`. The first consumers are the Sprint 01 tasks `TASK-002` to `TASK-009`, which add `modules/sim` and `apps/zener-spice-worker`.
* Toolchain on the development machine: CMake 4.2.3, Ninja 1.13.2, g++ 15.2 (no clang), pkg-config 2.5.1, vcpkg `2026.10.16` cloned in full with `VCPKG_ROOT` set.
* `libngspice` 45.2 comes from the system package; its `ngspice.pc` reports `Version: 45.2` and installs only `ngspice/sharedspice.h` as public header. No target in this change links it.
* Scope, dependencies and approved values are in `proposal.md`; the task card is `docs/backlog/tasks/TASK-001-headless-cmake-vcpkg.md`.

## Goals / Non-Goals

**Goals:**
* One configure, build and test command per preset, with no Qt anywhere.
* A build skeleton that later modules join by adding one `add_subdirectory` line and calling shared helper functions.
* Failures of the system `libngspice` requirement that name the cause and the fix.

**Non-Goals:**
* Any module, executable or generated code.
* CI, AppImage, Windows or macOS support, MSVC flags.
* Linking, running or suppressing leaks from `libngspice` (`TASK-003`).

## Decisions

**D1. Root `CMakeLists.txt` only wires.** It sets C++20 with extensions off, declares the two `ZENER_ENABLE_*` options (default `OFF`, no effect yet), includes the three `cmake/` files, calls `find_package(SystemNgspice REQUIRED)`, and adds `tests/` under `enable_testing()`. Modules added later are listed as `add_subdirectory(modules/<name>)` lines. Minimum CMake version 3.28.

**D2. Per-target options through one interface library.** `cmake/CompilerWarnings.cmake` and `cmake/Sanitizers.cmake` define `zener_options`, an `INTERFACE` library carrying warning and sanitizer flags. Zener targets link it; vcpkg ports are never touched, so `-Werror` cannot break a dependency.
* Warnings: `-Wall -Wextra -Wpedantic -Wshadow -Wconversion`, plus `-Werror` when `ZENER_WARNINGS_AS_ERRORS` is `ON` (set by every preset). Conversion warnings suit a codebase that mixes `int64_t` nanometers and `double` quantities (`AGENTS.md` §3.9).
* Sanitizers: cache variable `ZENER_SANITIZER` with values empty, `address` or `thread`. `address` adds `address,undefined` with `-fno-sanitize-recover=all`, so undefined behavior halts the test instead of only printing a diagnostic; both add `-fno-omit-frame-pointer`.
* Alternative rejected: global `CMAKE_CXX_FLAGS`, which would also instrument and fail the vcpkg ports.

**D3. Presets.** A hidden `base` preset sets the Ninja generator, `binaryDir` `${sourceDir}/build/${presetName}`, `CMAKE_TOOLCHAIN_FILE` to `$env{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake`, the `ZENER_*` options and warnings as errors. Build presets with matching names inherit it:

| Preset | Build type | `ZENER_SANITIZER` |
| :--- | :--- | :--- |
| `debug` | Debug | none |
| `release` | Release | none |
| `headless` | RelWithDebInfo | none |
| `asan` | RelWithDebInfo | `address` |
| `tsan` | RelWithDebInfo | `thread` |

Sanitizer presets use RelWithDebInfo for usable stacks at tolerable speed. No preset builds a UI because none exists yet. A configure preset needs `VCPKG_ROOT`; without it the toolchain path is invalid and CMake reports a missing file.

**D4. Test presets and labels.** One test preset per build preset, `output.outputOnFailure` on, `execution.noTestsAction` set to `error`. Label exclusion by regex:

| Test preset | Excluded labels |
| :--- | :--- |
| `debug`, `release`, `headless` | `measurement` |
| `asan` | `timing`, `measurement` |
| `tsan` | `timing`, `ngspice`, `measurement` |

`asan` also sets `LSAN_OPTIONS=suppressions=${sourceDir}/cmake/lsan.supp`. On-demand runs use `ctest --test-dir build/headless -L measurement`.
* A `zener_add_gtest(<target> SOURCES ... LABELS ...)` helper in `cmake/` creates the test executable, links `zener_options` and GTest, and calls `gtest_discover_tests` with the labels. Multi-label handling in `gtest_discover_tests` must be measured when the helper is written, since list separators inside `PROPERTIES` are a known pitfall.

**D5. `FindSystemNgspice.cmake`.** Runs `pkg-config --modversion ngspice` on every configure, before `pkg_check_modules`, and fails unless the result is exactly `45.2`. This uses public interfaces only and, unlike `pkg_check_modules`, which caches its result, detects a removed or upgraded `libngspice` in an already configured tree. `message(FATAL_ERROR)` names the required version, the version found (if any) and `sudo apt install libngspice0-dev`. Then `pkg_check_modules(... IMPORTED_TARGET ngspice=45.2)` creates the target. On success it defines `Ngspice::Ngspice`, which only `sim_worker` may link (`AGENTS.md` §3.7). The check is unconditional at configure time, as the task requires; every Sprint 01 consumer needs it.

**D6. Testing the configuration failure.** A fixture project under `tests/smoke/ngspice_fixture/` includes only `cmake/FindSystemNgspice.cmake`, so it configures in milliseconds with no vcpkg. CTest runs it with `PKG_CONFIG_LIBDIR` set: empty directory (expects failure and the message), a directory holding a fake `ngspice.pc` with `Version: 45.1` (expects failure), and `Version: 45.2` (expects success). The third case guards against a check that always fails. Two more cases configure with `45.2` and then reconfigure the same build directory with `45.1` and with an empty directory, and expect failure. The script normalizes whitespace in the error output before matching, so line wrapping by CMake cannot break a pattern. These tests do not run `libngspice`, so they carry no `ngspice` label.

**D7. Smoke test.** `tests/smoke/BuildSmokeTests.cpp` asserts a trivial GoogleTest fact and round-trips a JSON object through `nlohmann::json`, so both pinned dependencies are exercised. It lives in `tests/smoke/`, recorded in `docs/Proposal.md` §5; `tests/integration/` stays reserved for headless MCP end-to-end tests.

**D8. `vcpkg.json`.** Manifest mode with `name`, `version-string`, dependencies `gtest` and `nlohmann-json`, `builtin-baseline` `9eec002df1cd109f8f104cd966a763daf9751489`, and `overrides` pinning `gtest` 1.18.0 and `nlohmann-json` 3.12.0 with `port-version` 2. Default triplet `x64-linux`. Dependencies stay uninstrumented under sanitizers; this was measured with `gtest` on ASan, UBSan and TSan.

**D9. No comments.** `.cmake`, `CMakeLists.txt`, `CMakePresets.json` and `cmake/lsan.supp` contain none; names and structure carry the intent (`AGENTS.md` §4).

## Risks / Trade-offs

* **Exact version pin breaks on an Ubuntu update** (for example 45.3) → intended: configuration fails with a message, and bumping the pin is a deliberate change.
* **`libngspice` is required even to build and test code that never links it** → accepted by the task; revisit when the vcpkg overlay port replaces the system package.
* **Uninstrumented `gtest` could yield sanitizer false positives later** → measured clean on a threaded test; if one appears, build the dependencies with a sanitizer triplet.
* **`-Wconversion -Werror` can reject valid numeric code on a newer compiler** → the flag is a CMake option and Zener-only; relax per target with evidence, never the tests.
* **Each preset reinstalls vcpkg dependencies into its own `vcpkg_installed`** → the vcpkg binary cache avoids rebuilds.
* **`lsan.supp` matches any stack frame in the library, so it would also hide leaks in Zener callbacks** → not exercised here; `TASK-003` measures it.
* **Manifest baseline requires a full vcpkg clone** → documented as a prerequisite in `proposal.md`.

## Open Questions

* The `license` field of `vcpkg.json` is omitted: no `LICENSE` file exists and "GNU GPLv3" does not say "only" or "or later". Deferrable; decide with the `LICENSE` file.
* CI deferral (`docs/Proposal.md` §6 versus the out-of-scope list) remains undecided by the developer; it does not change this design.
