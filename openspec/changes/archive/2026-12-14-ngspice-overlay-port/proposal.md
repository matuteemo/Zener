# Proposal

## Why

`libngspice` 45.2 from the Ubuntu package leaks 1 byte for every `external` source it parses (`dc 0 external`), so any `ctest --preset asan` run of a netlist with an external source fails (`TASK-005`, `docs/sync/009`). The leak sits in `libngspice`, so a `libngspice` we build ourselves is the only place to fix it without hiding future leaks behind a suppression. `docs/Proposal.md` §4.5 already plans an overlay port to replace the system package before CI and AppImage packaging; this change brings it forward. `@developer` chose this root-cause fix on 2026-12-11 over a scoped LSan suppression and over skipping `asan` for those tests.

## What Changes

* A `vcpkg` overlay port `ngspice` 45.2 for Linux, in `ports/ngspice/`, built from the official source tarball pinned by SHA512. It builds only the shared library (`--with-ngshared`) with the features the current tests use, and installs `ngspice/sharedspice.h`.
* One patch in the port frees the string that `ngspice` allocates for the `external` keyword and drops. It touches the voltage-source and current-source parameter code (`VSRC_EXTERNAL`, `ISRC_EXTERNAL`) and is verified against the 45.2 source first.
* The port installs `ngspice-config.cmake` and a version file, so `find_package(Ngspice 45.2 EXACT CONFIG REQUIRED)` provides the same target, `Ngspice::Ngspice`, that `modules/sim` links today. No file under `modules/` changes.
* `vcpkg-configuration.json` registers the overlay directory, and `vcpkg.json` lists `ngspice` for `linux`.
* `cmake/FindSystemNgspice.cmake` and the `pkg-config` discovery are replaced by `cmake/RequireNgspice.cmake`, which searches again on every configure and fails with a message that names the cause and the fix. `find_package(SystemNgspice REQUIRED)` in `CMakeLists.txt` becomes `include(RequireNgspice)`.
* The five `Ngspice*` smoke tests in `tests/smoke/CMakeLists.txt`, which test the `pkg-config` discovery, are replaced by tests of the new discovery (missing, wrong version, exact version, and both reconfigure cases), written first.
* `docs/Proposal.md` §4.5 stops listing the temporary system-package exception.
* `libngspice0-dev` and `pkg-config` stop being prerequisites of the developer machine.

## Capabilities

### New Capabilities

None. The change sets `skip_specs: true` in its `.openspec.yaml`, as `bootstrap-headless-build` and `interactive-external-sources` do for build and spike work. It adds no module behavior: `openspec/specs/` is still empty, and `TASK-008` writes the `sim` spec. **Decision for `@developer` approval:** I set this marker myself; reject it if you want a build spec.

### Modified Capabilities

None.

## Impact

* **Build files:** `CMakeLists.txt`, `cmake/FindSystemNgspice.cmake` (deleted), new `cmake/RequireNgspice.cmake`, `vcpkg.json`, new `vcpkg-configuration.json`, new `ports/ngspice/` (`vcpkg.json`, `portfile.cmake`, the patch, `usage`, and the CMake config templates).
* **Tests:** `tests/smoke/CMakeLists.txt`, `tests/smoke/CheckNgspiceDiscovery.cmake` and `tests/smoke/ngspice_fixture/`, whose `pkg-config` fixtures are replaced by CMake prefix fixtures.
* **Docs:** `docs/Proposal.md` §4.5 and the prerequisites of `docs/backlog/tasks/TASK-001-headless-cmake-vcpkg.md`.
* **Dependency (needs `@developer` approval):** `ngspice` 45.2, the same library and version as today, now built by `vcpkg` from upstream source instead of installed from Ubuntu. Its license must be GPLv3-compatible. The Ubuntu package declares `BSD-3-clause` for the code, but it is a repacked `45.2+ds` source, so the upstream tarball is audited first (task 1.2). The port in the vcpkg registry (version 41, Windows only, declared `CC-BY-SA-4.0`) is not used.
* **Behavior risk:** the Ubuntu library is linked with OpenMP; the new build is not. Numerical results must still pass every existing `ngspice` test unchanged.
* **Effect on `TASK-005`:** its task 5.1 (`ctest --preset asan` 67 of 67, with no suppression) is verified after this change merges and `TASK-005` is rebased onto `develop`. `TASK-005` stays `in-progress` until then, with its code kept on `feat/task-005-interactive-external-sources`.
* **Out of scope:** Windows and macOS builds (Phase 4); XSPICE, CIDER, OSDI and OpenMP features, which can become `vcpkg` features later; reporting the leak upstream; any change under `modules/` or `apps/`; CI workflows and AppImage packaging.
