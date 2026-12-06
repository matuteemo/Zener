# Proposal

## Why

Sprint 01 (the SPICE worker spike) needs a reproducible, Qt-free C++20 build with pinned dependencies and sanitizer presets before any module code exists. `docs/backlog/tasks/TASK-001-headless-cmake-vcpkg.md` is blocked on developer approval of this change because it introduces the build system and new dependencies (`AGENTS.md` §6). Every later Sprint 01 task (`TASK-002` to `TASK-009`) builds and tests on top of it.

## What Changes

* Root `CMakeLists.txt` with C++20, options `ZENER_ENABLE_PCB` and `ZENER_ENABLE_RENDER3D` (both `OFF`), and no Qt, Clipper2, Boost.Geometry, OpenCASCADE or Assimp.
* `CMakePresets.json` with `debug` (Debug), `release` (Release), `headless` (RelWithDebInfo), `asan` (address and undefined-behavior sanitizers) and `tsan` (thread sanitizer). Generator Ninja, binary directory `build/<preset>`. Warnings are errors, applied to Zener targets only. No preset builds a UI in this sprint.
* Test presets matching each build preset, failing when no test runs. CTest labels: `timing` (excluded from `asan` and `tsan`), `ngspice` (excluded from `tsan`) and `measurement` (excluded from every preset, run on demand with `ctest -L measurement`).
* `cmake/CompilerWarnings.cmake`, `cmake/Sanitizers.cmake` and `cmake/FindSystemNgspice.cmake`. The latter requires the `ngspice` pkg-config module at exactly version `45.2` and fails configuration with a clear message otherwise.
* `cmake/lsan.supp`, limited to `libngspice`, with no comments (`AGENTS.md` §4).
* `vcpkg.json` in manifest mode with `builtin-baseline` and `overrides` pinning `gtest` and `nlohmann-json`.
* `tests/smoke/BuildSmokeTests.cpp`: a GoogleTest suite that exercises `gtest` and parses and serializes JSON with `nlohmann-json`, registered with CTest. A CTest check proves that configuration fails when `ngspice.pc` is hidden.
* `.gitignore` gains `build/`, which holds every preset's build tree and `vcpkg_installed`.

## Capabilities

### New Capabilities

None. This change is build tooling and sets `skip_specs: true` in its `.openspec.yaml`: it adds no product behavior, and `config.yaml` maps specs one to one to `modules/`, with no `build` module.

### Modified Capabilities

None.

## Impact

* **New dependencies (need `@developer` approval, `AGENTS.md` §4):**

  | Dependency | Version (vcpkg `2026.10.16`, commit `9eec002df1cd109f8f104cd966a763daf9751489`) | License |
  | :--- | :--- | :--- |
  | `gtest` | 1.18.0 | BSD-3-Clause |
  | `nlohmann-json` | 3.12.0, port-version 2 | MIT |

  Both licenses are GPLv3-compatible. `nlohmann-json` is requested now because `TASK-009` and schema codegen use it.
* **Temporary exception:** system `libngspice` from Ubuntu `libngspice0-dev` 45.2+ds-1, because the vcpkg `ngspice` port does not support Linux (`docs/Proposal.md` §4.5). An overlay port must replace it before CI and AppImage packaging. Its licenses are mostly BSD-3-Clause, plus LGPL-2, GPL-2+ and GPL-3 (ADMS); no blocker was found, and this is not a legal review.
* **Measured on the development machine** (Ubuntu 26.04, CMake 4.2.3, Ninja 1.13.2, g++ 15.2): `ngspice.pc` reports `Version: 45.2`; `gtest` 1.18.0 builds and passes a threaded test under ASan, UBSan and TSan; no Qt package is installed.
* **Prerequisites:** vcpkg cloned in full (not shallow, so `builtin-baseline` can resolve) with `VCPKG_ROOT` set; `libngspice0-dev` installed.
* **Out of scope:** Qt 6, `zener-ui`, `pcb`, `render3d`, GitHub Actions CI, AppImage packaging, a vcpkg overlay port for `ngspice`, any code linking `libngspice`.
* **Deferred to `TASK-003`, where `libngspice` is first linked:** exercising `cmake/lsan.supp` and the `ngspice` label, and checking whether the suppression also hides leaks in Zener callbacks.
* **Files:** `CMakeLists.txt`, `CMakePresets.json`, `vcpkg.json`, `cmake/*`, `tests/smoke/BuildSmokeTests.cpp`, `.gitignore`. No existing source changes.
