# Tasks

## 1. Verify the premises (read-only)

- [x] 1.1 Download `ngspice-45.2.tar.gz` from the official source, record its SHA512, and read the voltage-source and current-source parameter code (`VSRC_EXTERNAL`, `ISRC_EXTERNAL`) and `INPgetValue`. Verify the 1-byte string of the `external` keyword is allocated and never freed, and write the exact files and lines into `design.md` D3. If the cause differs from `docs/sync/009` `[EXT-01]`, stop and tell `@developer`
- [x] 1.2 Audit the license of the tarball (`COPYING` and the files the configuration of D2 compiles) against GNU GPLv3 compatibility. Write the result into `design.md` Risks. If a component is not compatible, stop and tell `@developer`
- [x] 1.3 Run `./configure --help` on the tarball and write the exact option spellings for D2 into `design.md`. List the host tools the build needs (`make`, compiler, `autoconf`, `bison`, `flex` and any other) and verify that each is installed on the developer machine

## 2. Tests first

- [x] 2.1 Rewrite `tests/smoke/CMakeLists.txt`, `tests/smoke/CheckNgspiceDiscovery.cmake` and `tests/smoke/ngspice_fixture/` for `cmake/RequireNgspice.cmake` (D5): the five cases keep their meaning, the fake prefixes replace the `pkg-config` fixtures, and the reconfigure cases cover a stale `Ngspice_DIR`. Add a stub `cmake/RequireNgspice.cmake` that fails every configure. Verify that `ctest --preset headless -R Ngspice` builds and that the cases expecting success fail
- [x] 2.2 Verify that the cases expecting failure fail for the right reason, that is, they match the message of D5 only once it exists, and that `BuildSmokeTests` still passes

## 3. Approval stop

- [x] 3.1 Stop and wait until `@developer` approves the tests of group 2 in chat (`AGENTS.md` §4). Record the approval in the status log of the backlog task of this change

## 4. Discovery module

- [x] 4.1 Implement `cmake/RequireNgspice.cmake` (D4, D5): unset the cached `Ngspice_DIR`, call `find_package(Ngspice 45.2 EXACT CONFIG QUIET)` and fail with the message of D5. Verify `ctest --preset headless -R Ngspice` passes with the fake prefixes

## 5. Overlay port

- [ ] 5.1 Create `ports/ngspice/vcpkg.json` (`"version": "45.2"`, `"supports": "linux"`, license from task 1.2) and `ports/ngspice/usage`, then `vcpkg-configuration.json` with `"overlay-ports": ["./ports"]`. Verify `vcpkg` reads the overlay, for example with `vcpkg list` or a dry run of `vcpkg install` in manifest mode
- [ ] 5.2 Write `ports/ngspice/portfile.cmake` (D2) and the patch `ports/ngspice/fix-external-source-leak.patch` (D3). Verify the port builds from a clean `vcpkg` buildtree, the patch applies without fuzz, and `include/ngspice/sharedspice.h` and `lib/libngspice.so` are installed
- [ ] 5.3 Add `ports/ngspice/ngspice-config.cmake.in` and `ngspice-config-version.cmake.in` (D4) and install them into `share/ngspice/`. Verify a fixture that runs `find_package(Ngspice 45.2 EXACT CONFIG REQUIRED)` against the installed prefix gets a usable `Ngspice::Ngspice` target
- [ ] 5.4 Add `{"name": "ngspice", "platform": "linux"}` to `vcpkg.json`. Verify `cmake --preset headless` installs the port through the toolchain

## 6. Switch the build

- [ ] 6.1 Replace `find_package(SystemNgspice REQUIRED)` with `include(RequireNgspice)` in `CMakeLists.txt` and delete `cmake/FindSystemNgspice.cmake`. Verify a clean `cmake --preset headless` configures with no `pkg-config` involved, for example with `pkg-config` hidden from `PATH`
- [ ] 6.2 Verify `cmake --build --preset headless && ctest --preset headless` passes unchanged, and so do `asan` and `tsan` (with `ngspice` excluded). Compare the accuracy results of `TransientReferenceCircuitTests` with the values recorded before the change
- [ ] 6.3 Verify `ldd` on `zener-spice-worker` resolves `libngspice.so` from `vcpkg_installed` and not from `/usr/lib`, and that no `libgomp` dependency remains

## 7. Documentation and follow-up

- [ ] 7.1 Update `docs/Proposal.md` §4.5 to drop the temporary system-package exception, and the prerequisites of `docs/backlog/tasks/TASK-001-headless-cmake-vcpkg.md`. Verify no file outside `openspec/changes/archive/` still names `FindSystemNgspice` or `libngspice0-dev`, with `grep -rn`
- [ ] 7.2 Verify `grep -rn '//\|/\*'` finds no comment in the new `cmake/` and `tests/smoke/` files, and every new file is at most 500 lines. Comments in the patch file and in `portfile.cmake` are the only exception, if the format needs them; list them for `@developer`

## Workflow follow-up

- Create the backlog task for this change (`TASK-010`, owner `@claude`, auditor `@antigravity`, module `sim`) from `docs/backlog/templates/`, mark `TASK-005` `blocked` by it in its frontmatter, status log and `board.md`, with date and signature (`docs/backlog/README.md`), and add it to the Sprint 01 dependency order.
- Work on the branch `chore/ngspice-overlay-port` and open a pull request to `develop` when the tasks are done.
- After the merge, rebase `feat/task-005-interactive-external-sources` onto `develop`, run its task 5.1 (`ctest --preset asan`, 67 of 67, no suppression), move `TASK-005` to `audit` and ask `@antigravity` for the final sign-off in `docs/sync/009`.
- Archive the change after `@developer` approves the audit result.
