---
id: TASK-001
title: "Bootstrap headless CMake build, presets, vcpkg manifest and system libngspice"
phase: mvp
sprint: sprint-01-spice-spike
module: build
owner: claude
auditor: antigravity
status: done
updated: 2026-12-06
signed_by: "@claude"
depends_on: []
openspec: "bootstrap-headless-build"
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
  * `libngspice` from Ubuntu `libngspice0-dev` 45.2 through `pkg-config` (`ngspice.pc`), failing configuration on any other version. Temporary exception to vcpkg (`docs/Proposal.md` §4.5), replaced by the overlay port of `TASK-010`.
  * CTest labels: `timing` (excluded from the `asan` and `tsan` test presets), `ngspice` for every test that runs the uninstrumented `libngspice` (excluded from `tsan`), and `measurement` (excluded from all presets; run on demand).
  * Minimal GTest smoke test registered with CTest.
* **Prerequisites (developer machine):** vcpkg installed with `VCPKG_ROOT` set. `libngspice` is built by the overlay port of `TASK-010`, so `libngspice0-dev` and `pkg-config` are no longer needed.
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
* [x] OpenSpec change for the build bootstrap and its dependencies is approved by `@developer` before implementation
* [x] `headless` preset configures, builds, and passes CTest with zero Qt packages installed or linked
* [x] `asan` and `tsan` presets configure, build, and pass CTest cleanly
* [x] `ZENER_ENABLE_PCB` and `ZENER_ENABLE_RENDER3D` default to `OFF`
* [x] `vcpkg.json` pins exact versions of `gtest` and `nlohmann-json`
* [x] Configuration fails with a clear message when `libngspice` 45.2 is missing

## Audit Checklist
* [x] Matches `docs/Proposal.md` §4.5 and §5 layout (`cmake/`, `CMakePresets.json`, `vcpkg.json`)
* [x] `headless` build pulls in no Qt, Clipper2, Boost.Geometry, OpenCASCADE, or Assimp (`AGENTS.md` §3.4, §3.12)
* [x] Licenses of all dependencies (vcpkg and system `libngspice`) verified compatible with GNU GPLv3 (`AGENTS.md` §4)
* [x] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-05 | todo | @antigravity — Drafted for Sprint 01 (pending @developer approval)
* 2026-12-05 | todo | @claude — Revised after developer-approved audit
* 2026-12-05 | in-progress | @claude — OpenSpec change `bootstrap-headless-build` approved by @developer; implementation started
* 2026-12-05 | in-progress | @claude — Implemented per `bootstrap-headless-build`; `headless`, `asan`, `tsan`, `debug`, `release` configure, build and pass 5/5 CTest; no Qt, Clipper2, Boost, OpenCASCADE or Assimp in any cache or `ldd`
* 2026-12-05 | in-progress | @claude — Licenses: `gtest` 1.18.0 BSD-3-Clause; `nlohmann-json` 3.12.0 MIT (vcpkg); system `libngspice0` 45.2+ds-1 `debian/copyright` lists BSD-3-clause (167 entries), GPL-2+ (8), public-domain (5), LGPL-2 (4), PostgreSQL (3), BSD-4-clause (3), GPL-3 (2), Expat (2), CC-BY-SA-4.0 (1 plus 2 combined); file-level mapping and GPLv3 compatibility of the BSD-4-clause and CC-BY-SA-4.0 entries not reviewed
* 2026-12-05 | in-progress | @claude — Applied `docs/sync/004-task-001-build-bootstrap-audit.md`: `FindSystemNgspice` now checks `pkg-config --modversion` on every configure (two reconfigure tests written first and seen failing), `LABELS` guarded, whitespace normalized in fixture matching, `smoke/` added to `docs/Proposal.md` §5; `headless`, `asan`, `tsan`, `debug`, `release` pass 7/7
* 2026-12-05 | in-progress | @claude — `LIC-01` resolved: `debian/copyright` maps CC-BY-SA-4.0 to `doc/*` and `doc/INSTALL`, BSD-4-clause to `src/misc/getopt_bsd.h` and `src/misc/getopt_long_bsd.c`; `nm -D libngspice.so.0` shows 0 `getopt` symbols; LGPL-2, GPL-2+ and GPL-3 entries are GPLv3-compatible; not a legal review
* 2026-12-05 | audit | @claude — Acceptance criteria met and audit findings applied; ready for `@antigravity` audit checklist and `@developer` review
* 2026-12-05 | audit | @antigravity — Audit checklist passed (7/7 CTest across headless/asan/tsan/debug/release, zero forbidden dependencies, GPLv3-compatible licenses verified, zero code comments); ready for `@developer` approval to move to done
* 2026-12-06 | done | @claude — Approved by @developer; OpenSpec change `bootstrap-headless-build` archived as `openspec/changes/archive/2026-12-06-bootstrap-headless-build`
* 2026-12-11 | done | @claude — Prerequisites and the `libngspice` exception updated: `TASK-010` replaces the system package and `FindSystemNgspice.cmake` with an overlay port and `RequireNgspice.cmake`
