# Tasks

Acceptance criteria and audit checklist live in `docs/backlog/tasks/TASK-001-headless-cmake-vcpkg.md`; this list only orders the work. Decisions D1 to D9 are in `design.md`.

## 1. Tests first

- [x] 1.1 Write `tests/smoke/BuildSmokeTests.cpp` (GoogleTest fact plus `nlohmann::json` round-trip); verify it is not buildable yet because no `CMakeLists.txt` exists
- [x] 1.2 Write the `tests/smoke/ngspice_fixture/` project and the three CTest cases of D6 (missing, version `45.1`, version `45.2`); verify they cannot run yet for the same reason

## 2. Dependencies

- [x] 2.1 Write `vcpkg.json` with the baseline and overrides of D8; verify `vcpkg install --dry-run` in manifest mode resolves `gtest` 1.18.0 and `nlohmann-json` 3.12.0#2
- [x] 2.2 Write `cmake/FindSystemNgspice.cmake` (D5); verify the three fixture cases of 1.2 pass and the failure message names the required version, the found version and the install command

## 3. Build modules and root

- [x] 3.1 Write `cmake/CompilerWarnings.cmake` and `cmake/Sanitizers.cmake` (D2); verify a deliberate unused variable fails the build in a scratch target and the scratch target is then removed
- [x] 3.2 Write `cmake/lsan.supp` with a `libngspice`-only rule and no comments; verify the file has no comment lines
- [x] 3.3 Write the `zener_add_gtest` helper and measure multi-label handling in `gtest_discover_tests`; verify with a scratch test labelled `timing` and `ngspice` that `ctest -N -L timing` and `ctest -N -L ngspice` both list it, then remove it
- [x] 3.4 Write root `CMakeLists.txt` and `tests/CMakeLists.txt` (D1, D7); verify `ZENER_ENABLE_PCB` and `ZENER_ENABLE_RENDER3D` default to `OFF` in the cache

## 4. Presets

- [x] 4.1 Write `CMakePresets.json` with configure, build and test presets (D3, D4); verify `cmake --list-presets all` shows `debug`, `release`, `headless`, `asan` and `tsan` for each type
- [x] 4.2 Verify `cmake --preset headless && cmake --build --preset headless && ctest --preset headless --output-on-failure` passes
- [x] 4.3 Verify the same chain passes for `asan` and `tsan`, and for `debug` and `release`
- [x] 4.4 Verify exclusions: `ctest --preset <name> -N` for `asan` and `tsan` lists no test labelled as excluded in D4, and `ctest --test-dir build/headless -L measurement -N` works on demand

## 5. Repository hygiene and final verification

- [x] 5.1 Add `build/` to `.gitignore` and verify `git status --short` shows no build output after all presets were built
- [x] 5.2 Verify the headless build uses no Qt, Clipper2, Boost.Geometry, OpenCASCADE or Assimp: grep the `CMakeCache.txt` of every preset and `ldd` the smoke test binary
- [x] 5.3 Verify configuration fails with the documented message when `ngspice.pc` is hidden, running `cmake --preset headless` with `PKG_CONFIG_LIBDIR` pointing at an empty directory
- [x] 5.4 Verify zero comments in every new `.cmake`, `CMakeLists.txt`, `.json`, `.supp` and `.cpp` file, and every file is at most 500 lines
- [x] 5.5 Record dependency licenses (`gtest` BSD-3-Clause, `nlohmann-json` MIT, system `libngspice`) in the `TASK-001` status log for the auditor

## 6. Audit fixes (`docs/sync/004-task-001-build-bootstrap-audit.md`)

- [x] 6.1 Add reconfigure cases and whitespace normalization to `tests/smoke/CheckNgspiceDiscovery.cmake` and verify the two reconfigure tests fail against the cached implementation
- [x] 6.2 Rewrite `cmake/FindSystemNgspice.cmake` to check `--modversion` on every configure and verify all 7 smoke tests pass and an already configured `headless` tree fails with `ngspice.pc` hidden, without `--fresh`
- [x] 6.3 Guard `LABELS` in `cmake/ZenerTesting.cmake` and verify the generated test properties hold no dangling `LABELS` and a two-label test is still listed by both labels
- [x] 6.4 Record `smoke/` in `docs/Proposal.md` §5 and align `design.md` D2, D5, D6 and D7 with the implementation
- [x] 6.5 Verify all five presets again, then record the `libngspice` license mapping and the move to `audit` in `TASK-001`

## Workflow follow-up

- Update `TASK-001` status in its frontmatter, its `## Status Log` and `board.md`, with date and signature, when it moves to `in-progress` and to `audit`.
- Archive the change after `@developer` approves the audit result.
