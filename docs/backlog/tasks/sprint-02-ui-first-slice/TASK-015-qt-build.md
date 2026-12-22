---
id: TASK-015
title: "Build Qt 6 through vcpkg for the UI presets"
phase: mvp
sprint: sprint-02-ui-first-slice
module: build
owner: claude
auditor: antigravity
status: todo
updated: 2026-12-21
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
  * List of the system packages that `qtbase` needs, taken from the output of vcpkg. `@developer` installs them.
  * A `ui` feature in the vcpkg manifest with `qtbase` 6.11.2, without its defaults: `widgets`, `opengl`, `egl`, `wayland`, `xcb`, `xcb-xlib`, `fontconfig`, `harfbuzz`, `png` and `pcre2`.
  * The CMake option `ZENER_ENABLE_UI`, enabled only in `debug` and `release`.
* **Out of scope:**
  * The `zener-ui` module and `apps/zener`, which belong to the change of `@antigravity`.
  * Other Qt modules, packaging and CI.

## Target Files
* `vcpkg.json`
* `CMakeLists.txt`
* `CMakePresets.json`
* `tests/CMakeLists.txt`
* `tests/smoke/QtSmokeTests.cpp`

## Test First
Write the tests before the code and stop until `@developer` approves them in chat (`AGENTS.md` §4):
* Assertions:
  1. On the `offscreen` platform, a window that holds a `QOpenGLWidget` is created and shown without a display.
  2. The Qt version at run time is 6.11.2.
* Verification command: `cmake --preset debug && cmake --build --preset debug && ctest --preset debug -R "QtSmokeTests" --output-on-failure`

## Acceptance Criteria
* [ ] `QtSmokeTests` passes under `debug` and `release`
* [ ] No Qt entry appears in the `CMakeCache.txt` of `headless`, `asan` and `tsan`, and their suites still pass
* [ ] The system packages are listed in the status log of this card
* [ ] If Qt does not build, the task moves to `blocked` and `@developer` decides before the UI code starts

## Audit Checklist
* [ ] The dependency matches what `@developer` approved in `proposal.md`: version, features and presets
* [ ] Tests written first and untouched to force a pass (`AGENTS.md` §4)
* [ ] Module encapsulation holds, the core stays Qt-free and there are no code comments (`AGENTS.md` §3, §4)

## Status Log
* 2026-12-21 | todo | @claude — Created from group 2 of `openspec/changes/add-session-core/tasks.md`, on @developer order
