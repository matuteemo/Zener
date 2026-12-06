---
id: TASK-001
title: "Bootstrap headless CMake build, presets, vcpkg manifest and system libngspice"
phase: mvp
sprint: sprint-01-spice-spike
module: build
owner: claude
auditor: antigravity
status: todo
updated: 2026-12-05
signed_by: "@claude"
depends_on: []
openspec: "pending-proposal"
created: 2026-12-05
---

# TASK-001 — Bootstrap headless CMake build, presets, vcpkg manifest and system libngspice

## Goal
Set up the minimal C++20 CMake build system, presets (`debug`, `release`, `headless`, `asan`, `tsan`), a `vcpkg.json` manifest with pinned `gtest` and `nlohmann-json`, and discovery of the system `libngspice`, so the SPICE worker spike can be built and tested without Qt.

## Scope
* **In scope:**
  * Root `CMakeLists.txt` with C++20 standard, `ZENER_ENABLE_PCB` (`OFF`), and `ZENER_ENABLE_RENDER3D` (`OFF`).
  * `CMakePresets.json` defining `debug`, `release`, `headless`, `asan`, and `tsan`. No preset builds a UI in this sprint.
  * `cmake/CompilerWarnings.cmake`, `cmake/Sanitizers.cmake`, and an LSan suppressions file for the uninstrumented `libngspice` (suppressions limited to that library).
  * `vcpkg.json` in manifest mode pinning `gtest` and `nlohmann-json` with `builtin-baseline` and `overrides` (both approved by `@developer`).
  * `libngspice` from Ubuntu `libngspice0-dev` 45.2 through `pkg-config` (`ngspice.pc`), failing configuration on any other version. Temporary exception to vcpkg (`docs/Proposal.md` §4.5); the vcpkg `ngspice` port does not support Linux.
  * CTest labels: `timing` (excluded from the `asan` and `tsan` test presets), `ngspice` for every test that runs the uninstrumented `libngspice` (excluded from `tsan`), and `measurement` (excluded from all presets; run on demand).
  * Minimal GTest smoke test registered with CTest.
* **Prerequisites (developer machine):** vcpkg installed with `VCPKG_ROOT` set; `libngspice0-dev` installed.
* **Out of scope:**
  * Qt 6 dependencies, `zener-ui`, `pcb`, `render3d`, GitHub Actions CI workflows, AppImage packaging, a vcpkg overlay port for `ngspice`.

## Target Files
* `CMakeLists.txt`
* `CMakePresets.json`
* `vcpkg.json`
* `cmake/CompilerWarnings.cmake`
* `cmake/Sanitizers.cmake`
* `cmake/FindSystemNgspice.cmake`
* `cmake/lsan.supp`
* `tests/smoke/BuildSmokeTests.cpp`

## Test First
Write the test before wiring production targets (`AGENTS.md` §4):
* Test file: `tests/smoke/BuildSmokeTests.cpp` (minimal `gtest` suite registered via `gtest_discover_tests` / CTest).
* Verification commands:
  * `cmake --preset headless && cmake --build --preset headless && ctest --preset headless --output-on-failure`
  * `cmake --preset asan && cmake --build --preset asan && ctest --preset asan --output-on-failure`

## Acceptance Criteria
* [ ] OpenSpec change for the build bootstrap and its dependencies is approved by `@developer` before implementation
* [ ] `headless` preset configures, builds, and passes CTest with zero Qt packages installed or linked
* [ ] `asan` and `tsan` presets configure, build, and pass CTest cleanly
* [ ] `ZENER_ENABLE_PCB` and `ZENER_ENABLE_RENDER3D` default to `OFF`
* [ ] `vcpkg.json` pins exact versions of `gtest` and `nlohmann-json`
* [ ] Configuration fails with a clear message when `libngspice` 45.2 is missing

## Audit Checklist
* [ ] Matches `docs/Proposal.md` §4.5 and §5 layout (`cmake/`, `CMakePresets.json`, `vcpkg.json`)
* [ ] `headless` build pulls in no Qt, Clipper2, Boost.Geometry, OpenCASCADE, or Assimp (`AGENTS.md` §3.4, §3.12)
* [ ] Licenses of all dependencies (vcpkg and system `libngspice`) verified compatible with GNU GPLv3 (`AGENTS.md` §4)
* [ ] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-05 | todo | @antigravity — Drafted for Sprint 01 (pending @developer approval)
* 2026-12-05 | todo | @claude — Revised after developer-approved audit
