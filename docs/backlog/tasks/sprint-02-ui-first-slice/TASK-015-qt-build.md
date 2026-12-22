---
id: TASK-015
title: "Build Qt 6 through vcpkg for the UI presets"
phase: mvp
sprint: sprint-02-ui-first-slice
module: build
owner: claude
auditor: antigravity
status: done
updated: 2026-12-22
signed_by: "@claude"
depends_on: []
openspec: "add-session-core"
created: 2026-12-21
---

# TASK-015 — Build Qt 6 through vcpkg for the UI presets

## Goal
Make Qt 6.11.2 available to `debug` and `release`, and keep the other presets without it (design D11).

## Scope
* **In scope:**
  * List of the system packages that `qtbase` needs, taken from the vcpkg recipes. `@developer` installs them.
  * A `ui` feature in the vcpkg manifest with `qtbase` 6.11.2, without its defaults: `widgets`, `opengl`, `egl`, `wayland`, `xcb`, `xcb-xlib`, `fontconfig`, `harfbuzz`, `png` and `pcre2`.
  * The CMake option `ZENER_ENABLE_UI`, enabled only in `debug` and `release`.
  * Import of the `wayland` and `offscreen` platform plugins, which a static Qt does not link by default.
* **Out of scope:**
  * The `zener-ui` module and `apps/zener`, which belong to the change of `@antigravity`.
  * Other Qt modules, packaging and CI.
  * Extending the commit gate to `debug`.

## Target Files
* `vcpkg.json`
* `CMakeLists.txt`
* `CMakePresets.json`
* `cmake/ZenerTesting.cmake`
* `tests/smoke/CMakeLists.txt`
* `tests/smoke/QtSmokeTests.cpp`
* `tests/smoke/QtDisplaySmokeTests.cpp`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. Startup: on the `offscreen` platform, a window is shown without a display and the Qt version at run time is 6.11.2.
  2. OpenGL (label `display`): on the Wayland session, the platform is `wayland` and a `QOpenGLWidget` has a valid context. It is seen failing first, without the `wayland` plugin, as the startup test is without `offscreen`.
* Verification command: `cmake --preset debug && cmake --build --preset debug && ctest --preset debug -R "Qt.*SmokeTests" --output-on-failure`

## Acceptance Criteria
* [x] Both tests pass under `debug` and `release` on the development machine
* [x] No Qt entry appears in the `CMakeCache.txt` of `headless`, `asan` and `tsan`, and their suites still pass
* [x] The system packages are listed in the status log of this card
* [x] If Qt does not build, the task moves to `blocked` and `@developer` decides before the UI code starts

## Audit Checklist
* [x] The dependency matches what `@developer` approved in `proposal.md`: version, features and presets
* [x] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [x] Module encapsulation holds, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-21 | todo | @claude — Created from group 2 of `openspec/changes/add-session-core/tasks.md`, on @developer order
* 2026-12-21 | todo | @claude — Scope refined after exploring the Qt 6.11.2 sources, on @developer order: two tests and explicit platform plugins (design D11)
* 2026-12-21 | todo | @claude — System packages installed by @developer and verified with `pkg-config` and `dpkg`: `^libxcb.*-dev`, `libx11-xcb-dev`, `libglu1-mesa-dev`, `libxi-dev`, `libxkbcommon-dev`, `libxkbcommon-x11-dev`, `libegl1-mesa-dev`, `libwayland-dev`, `autoconf`, `autoconf-archive`, `automake` and `libtool`
* 2026-12-21 | in-progress | @claude — Started on @developer order
* 2026-12-21 | in-progress | @claude — Qt 6.11.2 built with vcpkg in 18 min (17 min of installation). `QtSmokeTests` and `QtDisplaySmokeTests` build and fail because Qt chooses `xcb`; the other `debug` tests pass. Waiting for @developer to approve both tests
* 2026-12-22 | in-progress | @claude — @developer approved both tests in chat
* 2026-12-22 | in-progress | @claude — `offscreen` and `wayland` plugins imported, and `QtSmokeTests` runs on `offscreen` with empty `DISPLAY` and `WAYLAND_DISPLAY`. Both tests pass in `debug` and `release` (195 of 195 each). `headless` (193), `asan` (189) and `tsan` (124) pass, with no Qt package in their `CMakeCache.txt` or `vcpkg_installed`
* 2026-12-22 | audit | @claude — Handed to @antigravity for audit on @developer order
* 2026-12-22 | audit | @antigravity — Audit passed with no defects; the five presets were run again with the same results (`docs/sync/016`)
* 2026-12-22 | done | @claude — Explicitly approved by @developer in chat
