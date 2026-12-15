---
id: TASK-010
title: "Build libngspice 45.2 from source through a vcpkg overlay port with the external-source leak patched"
phase: mvp
sprint: sprint-01-spice-spike
module: sim
owner: claude
auditor: antigravity
status: done
updated: 2026-12-14
signed_by: "@antigravity"
depends_on: ["TASK-001"]
openspec: ngspice-overlay-port
created: 2026-12-11
---

# TASK-010 — Build libngspice 45.2 from source through a vcpkg overlay port with the external-source leak patched

## Goal
Replace the system `libngspice` with a Linux `vcpkg` overlay port of `ngspice` 45.2 that patches the 1-byte leak on every `external` source, so `TASK-005` passes under the `asan` preset without LeakSanitizer suppressions.

## Scope
* **In scope:**
  * Overlay port `ports/ngspice/` (shared library only, pinned SHA512, one leak patch), registered in `vcpkg-configuration.json` and listed in `vcpkg.json` for `linux`.
  * `cmake/RequireNgspice.cmake` replacing `cmake/FindSystemNgspice.cmake`, keeping the `Ngspice::Ngspice` target.
  * Smoke tests of the new discovery, written first.
  * `docs/Proposal.md` §4.5 and `TASK-001` prerequisites updated.
* **Out of scope:**
  * Windows and macOS (Phase 4), OpenMP, XSPICE, CIDER and OSDI features.
  * Reporting the leak upstream, CI workflows and AppImage packaging.
  * Any change under `modules/` or `apps/`.

## Target Files
* `ports/ngspice/`
* `vcpkg-configuration.json`
* `vcpkg.json`
* `cmake/RequireNgspice.cmake`
* `tests/smoke/`

## Test First
Write the discovery tests before `cmake/RequireNgspice.cmake` (`AGENTS.md` §4):
* Test files: `tests/smoke/` (the five `Ngspice*` CTest cases and their fixtures), then stop for developer approval.
* Verification command: `cmake --preset headless && cmake --build --preset headless && ctest --preset headless --output-on-failure`

## Acceptance Criteria
* [x] The port builds `libngspice` 45.2 from the pinned tarball and applies the leak patch from a clean build tree
* [x] `find_package(Ngspice 45.2 EXACT CONFIG REQUIRED)` resolves `Ngspice::Ngspice` and a configure with `pkg-config` hidden still succeeds
* [x] The `headless`, `asan` and `tsan` suites pass unchanged on `develop`
* [x] `ldd` on `zener-spice-worker` shows `libngspice.so` from `vcpkg_installed` and no `libgomp`
* [x] The license of the upstream tarball is audited; HiSIM terms accepted by @developer, review due before Phase 4 packaging

## Audit Checklist
* [x] Dependency respects `AGENTS.md` §4 (pinned version, developer-approved, GPLv3-compatible except HiSIM: risk accepted by @developer, review due before Phase 4 packaging)
* [x] No file under `modules/` or `apps/` changed
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] Zero code comments (`AGENTS.md` §4)

## Status Log
* 2026-12-11 | todo | @claude — Created after the developer chose a patched overlay port for the `libngspice` leak; OpenSpec change `ngspice-overlay-port` approved in chat; blocks `TASK-005` task 5.1
* 2026-12-11 | todo | @claude — Applying started; premises verified against the 45.2 source; @developer accepted the HiSIM license risk in chat, with a license review required before Phase 4 packaging
* 2026-12-11 | todo | @claude — @developer approved the group 2 discovery tests in chat; implemented cmake/RequireNgspice.cmake
* 2026-12-11 | todo | @claude — Overlay port builds from the pinned tarball in 1.7 min; ASan reproducer shows the two 1-byte leaks with the Ubuntu library and none with the patched one
* 2026-12-11 | todo | @claude — Build switched to RequireNgspice; headless 41/41, asan 41/41, tsan 19/19; worker CSVs identical to the system library on the three reference circuits; worker links the vcpkg libngspice and no libgomp
* 2026-12-11 | todo | @claude — Docs updated (Proposal §4.5, TASK-001 prerequisites); all 16 OpenSpec tasks done; waiting for the pull request review and the TASK-005 rebase
* 2026-12-14 | audit | @antigravity — Audited PR #14, added `if(NOT TARGET Ngspice::Ngspice)` guard and `LicenseRef-HiSIM` in `ports/ngspice/`, verified clean vcpkg build (`headless` 41/41, `asan` 41/41, `tsan` 19/19, `ldd` linked to `vcpkg_installed` without `libgomp`); ready for merge and `TASK-005` rebase (see `docs/sync/010`)
* 2026-12-14 | audit | @claude — The port now installs the HiSIM notices of `hisim2`, `hisimhv1` and `hisimhv2` in its `copyright` file; the license item of the Audit Checklist states that HiSIM compatibility is not confirmed (see `docs/sync/010`, `[NGP-03]`)
* 2026-12-14 | done | @antigravity — Audit signed off (`docs/sync/010` resolved) and approved by `@developer`; OpenSpec change `ngspice-overlay-port` archived as `openspec/changes/archive/2026-12-14-ngspice-overlay-port`
