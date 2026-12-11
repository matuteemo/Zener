# Design

## Context

* Today `CMakeLists.txt` calls `find_package(SystemNgspice REQUIRED)`. `cmake/FindSystemNgspice.cmake` runs `pkg-config --modversion ngspice` on every configure, fails unless it prints exactly `45.2`, and aliases `PkgConfig::ZENER_NGSPICE` as `Ngspice::Ngspice`. Only `modules/sim/CMakeLists.txt` links that target, to `sim_worker`; no other file names the package. `tests/smoke/` tests the discovery with five CTest cases that configure a fixture project with `PKG_CONFIG_LIBDIR` pointing at fake `ngspice.pc` files (`bootstrap-headless-build` D5, D6).
* The system library is `45.2+ds` from Ubuntu (`libngspice0-dev`), declared `BSD-3-clause`, linked with `libgomp`. `docs/sync/009` `[EXT-01]` traced the leak to the `external` keyword: it is declared as a string parameter, `INPgetValue` allocates a 1-byte `""` with `calloc`, and the voltage-source and current-source parameter code sets `isExternal = 1` without freeing it. No Zener frame appears in the leak report. This is the analysis of `@antigravity`; the 45.2 source could not be downloaded here to check it (task 1.1).
* The `vcpkg` registry in `builtin-baseline` `9eec002df1` has a port `ngspice` version 41, `"supports": "!(linux | osx | arm | uwp)"`, built with MSBuild. It cannot be used on Linux and is the wrong version.
* The `vcpkg` toolchain file is already set by `CMakePresets.json` (`base` preset), and `vcpkg.json` is in manifest mode with a baseline.

## Goals / Non-Goals

**Goals:**
* `ctest --preset asan` passes for netlists with `external` sources with no LSan suppression.
* The worker keeps linking `Ngspice::Ngspice`; no file under `modules/` or `apps/` changes.
* A wrong or missing `libngspice` still fails at configure time with a message that names the cause and the fix.
* The build no longer needs `libngspice0-dev` or `pkg-config`.

**Non-Goals:**
* Windows and macOS. The port declares `"supports": "linux"` and the manifest dependency is qualified by platform, so Phase 4 adds the other platforms.
* Features beyond what the current tests use (D2).
* Changing how the worker uses `ngspice`.

## Decisions

**D1. Overlay port in `ports/ngspice/`, registered in `vcpkg-configuration.json`.** An `overlay-ports` entry in the manifest's `vcpkg-configuration.json` makes the port win over the registry port of the same name. `vcpkg.json` adds `{"name": "ngspice", "platform": "linux"}`. Overlay versions are not pinned by `overrides` or the baseline, so the version lives in the port (`45.2`) and the smoke tests check it.
* Rejected: `VCPKG_OVERLAY_PORTS` in `CMakePresets.json`. It reaches only configures through the CMake toolchain and not the `vcpkg` command line.
* Rejected: patching the registry port. It is version 41 and Windows only.

**D2. Port build.** `ports/ngspice/portfile.cmake` downloads `ngspice-45.2.tar.gz` with `vcpkg_from_sourceforge` (`REPO ngspice/ng-spice-rework`), pinned by the SHA512 computed in task 2.1, applies the patch of D3 and builds with `vcpkg_configure_make`, `vcpkg_install_make` and `vcpkg_check_linkage(ONLY_DYNAMIC_LIBRARY)`. It builds the shared library only (`--with-ngshared`), with no X11, no readline and no OpenMP, XSPICE, CIDER or OSDI, because the worker tests use none of them. The spelling of each option is taken from `./configure --help` of the 45.2 tarball in task 2.1.
* Dropping OpenMP is a deliberate choice: the worker runs one circuit per process, and a thread pool inside `libngspice` would add nondeterminism to timing and results. If `@developer` wants the Ubuntu feature set, each feature becomes a `vcpkg` feature of the port.
* `libngspice.so` lands in `vcpkg_installed/<triplet>/lib`. CMake adds the directory of an imported shared library to the build RPATH, so test and worker executables find it. An install RPATH for the AppImage is outside this change.

**D3. The patch.** `ports/ngspice/fix-external-source-leak.patch` frees the string allocated for the `external` keyword in the voltage-source and current-source parameter functions, where they set `isExternal` and ignore `value->sValue`. The exact files and lines come from the 45.2 source in task 1.1. If the source shows a different cause than `docs/sync/009` states, the design is revised before any patch is written.

**D4. `Ngspice::Ngspice` from installed config files.** The port installs `share/ngspice/ngspice-config.cmake` and `ngspice-config-version.cmake`. The config file defines an imported shared target `Ngspice::Ngspice` whose include directory holds `ngspice/sharedspice.h` and whose location is `lib/libngspice.so` of the same prefix. The version file reports `45.2` and accepts only that exact version, so `find_package(Ngspice 45.2 EXACT CONFIG REQUIRED)` keeps the "exactly 45.2" rule that `FindSystemNgspice` has. `cmake/RequireNgspice.cmake` wraps that call: it first removes the cached `Ngspice_DIR` so every configure searches again (a cached directory would hide a prefix that changed to a wrong version, which is what `pkg-config` did on every run), then calls `find_package(Ngspice 45.2 EXACT CONFIG QUIET)` and, if it is not found, stops with the message of D5. `CMakeLists.txt` replaces its `find_package(SystemNgspice REQUIRED)` line with `include(RequireNgspice)`.
* Rejected: keeping `pkg-config` against the `ngspice.pc` that `--with-ngshared` also installs. It keeps `pkg-config` as a prerequisite and a second discovery mechanism.
* Rejected: `find_library` in `CMakeLists.txt`. It spreads version checking and the target definition into the root file.

**D5. Smoke tests of the discovery.** The five existing cases keep their names and meaning (missing, wrong version, exact version, reconfigure to wrong, reconfigure to missing), with `Ngspice` replaced by the new mechanism. The fixture project in `tests/smoke/ngspice_fixture/` includes only `cmake/RequireNgspice.cmake`, as it includes `FindSystemNgspice.cmake` today, with `CMAKE_PREFIX_PATH` pointing at a fake prefix: an empty directory (missing), a prefix whose version file reports `45.1` (wrong) and one that reports `45.2` (exact). The fake prefixes hold only the config and version files; CMake does not check an imported location at configure time, so the fixtures still configure in milliseconds with no `vcpkg`. The failure message names the required version, the found version and the fix (configure with the `vcpkg` toolchain so the overlay port builds it). These tests are written first and approved by `@developer` before the port exists (`AGENTS.md` §4).

**D6. How the leak fix is verified.** The leak is checked by the five `asan` tests of `TASK-005` that need a clean run (`StressTogglesAndSweepsRunToTheEnd`, `OpenSwitchBlocksTheLed`, `WiperAtGroundBlocksTheLed` and both `ClosedSwitchMatchesTheWiperPosition` cases). The worker on `develop` registers no external-source callbacks, so a reproducer there would test a different failure; I expect this, and I did not run it. Verification therefore happens after the rebase of `TASK-005` onto `develop`, as its task 5.1. Within this change, the evidence is that the patch applies during the port build and that the full `headless`, `asan` and `tsan` suites on `develop` pass unchanged with the new library, which also covers the numerical risk of dropping OpenMP.

**D7. Removal of the system package.** `cmake/FindSystemNgspice.cmake` is deleted. `docs/Proposal.md` §4.5 drops the temporary exception, and the prerequisites of `TASK-001` stop listing `libngspice0-dev`. The first configure after this change builds `ngspice` from source (a few minutes, then cached by `vcpkg`); developers delete their `build/` directories once, because their cache holds the old `pkg-config` variables.

## Risks / Trade-offs

* [The upstream tarball may carry components whose license is not GPLv3-compatible, because Ubuntu ships a repacked `+ds` source] → task 1.2 audits the tarball's `COPYING` and the files the chosen configuration compiles, before any port code is written. If a component is not compatible, the feature is excluded or `@developer` decides.
* [The leak analysis comes from disassembly by `@antigravity`] → task 1.1 reads the 45.2 source first. If the cause differs, the design is revised.
* [The build needs `make`, a C compiler and possibly more host tools, and a network download from SourceForge, which was unreachable from the sandbox used for this plan] → task 2.1 lists the real host prerequisites. `vcpkg` caches the tarball and the built package; the SHA512 keeps the input reproducible.
* [A different `ngspice` build can change numerical results] → every existing `ngspice` test runs unchanged, with the accuracy tolerances of `TASK-004` and `TASK-005`.
* [`ONLY_DYNAMIC_LIBRARY` makes `vcpkg` build the port as shared even on a static triplet, which prints a warning] → accepted; it is how the Windows port already behaves.
* [The overlay replaces the registry port for every platform, so Windows and macOS lose the registry port] → both are Phase 4, and the manifest qualifies the dependency by platform until then.

## Migration Plan

Merge this change, then rebase `feat/task-005-interactive-external-sources` onto `develop` and run its task 5.1. To roll back, revert the merge commit: `FindSystemNgspice.cmake` and the old smoke tests return with it, and the system package is required again.
