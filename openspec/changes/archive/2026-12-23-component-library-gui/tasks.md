# Tasks

## 1. Branch Preparation

- [x] 1.1 Create a new branch from `develop` (separate from the uncommitted `feat/add-wire-editing` work) and verify `git status` is clean before editing code

## 2. Tests (Test-First)

- [x] 2.1 Add minimal declarations, empty stubs, and `modules/ui/CMakeLists.txt` wiring for `UiIcons`, `ComponentLibraryPanel`, `HelpDialog`, `SchematicCanvas` drop handlers, and `MainWindow` layout state methods so the new tests compile, and verify configuration succeeds with the `debug` preset
- [x] 2.2 Replace `modules/ui/tests/ComponentMenuTests.cpp` with library panel tests verifying all nineteen shipped components across the five categories, distinct non-empty icons matching symbols, click-to-place behavior, active-simulation disabling, and case-insensitive search filtering (including empty-category hiding and clearing), and verify tests build and fail against stubs
- [x] 2.3 Add `SchematicCanvas` drag-and-drop tests covering `dragEnterEvent`/`dragMoveEvent` grid-snapped preview, `dropEvent` emitting `PlaceComponent` with rotation `0`, and rejection while running or paused, and verify tests build and fail against stubs
- [x] 2.4 Add `MainWindow` tests covering the absence of component category menus in the menu bar, icon-only toolbar buttons with tooltips (`library toggle`, `Play`, `Pause`, `Stop`, `Clear`, `?`), library close/reopen toggle, non-modal `?` help window creation and single-instance raising, and isolated `QSettings` layout state save/restore (including corrupt/missing fallback), and verify tests build and fail against stubs
- [x] 2.5 Stop and obtain explicit developer approval for the tests written in tasks 2.2-2.4 before modifying production code (`AGENTS.md` section 4)

## 3. Icons and Library Panel

- [x] 3.1 Implement `UiIcons` (`QPainter` toolbar icons for library toggle, `Play`, `Pause`, `Stop`, `Clear`, and `?`, plus symbol icons rendered from `symbolOf()` and `drawSymbolBody()` using the restrained non-neon palette) and verify the icon tests pass
- [x] 3.2 Implement `ComponentLibraryPanel` (`QDockWidget` docked left by default, closable/movable/floatable, search input with clear button, collapsible 5-category `QTreeWidget`, `QAction` registration, click placement, disabled state during active simulation, and `QDrag` with MIME `application/x-zener-component`) and verify library panel tests pass

## 4. Canvas Drag and Drop

- [x] 4.1 Implement `SchematicCanvas` drag-and-drop (`setAcceptDrops(true)`, `dragEnterEvent`, `dragMoveEvent`, `dragLeaveEvent`, `dropEvent`) reusing `gridPointAt` and `CircuitPainter::drawComponentPreview` and blocking drops while simulating, and verify canvas drag-and-drop tests pass

## 5. Header, Help Window and Layout Persistence

- [x] 5.1 Implement `HelpDialog` (non-modal `QDialog` titled `Mouse and keys` reusing the existing `gestures` text) and verify help window tests pass
- [x] 5.2 Refactor `MainWindow` to remove the five header component menus and fixed right-hand gesture dock, add the single icon-only top toolbar (`library toggle`, `Play`, `Pause`, `Stop`, `Clear`, expanding spacer, `?`), wire `ComponentLibraryPanel` and `HelpDialog`, set stable `objectName` values, and add `saveLayoutState(QSettings&)` / `restoreLayoutState(QSettings&)` wired in `apps/zener/main.cpp` (with `QCoreApplication` org/app identity), and verify `MainWindowTests` and `ShippedComponentUiTests` pass

## 6. Verification

- [x] 6.1 Run the `debug` preset build and all `ui` unit tests (`ctest --preset debug -R "WiringCanvas|MainWindow|ShippedComponent|SignalPlot|ParameterDialog|InstrumentUi"`) and verify every test passes
- [x] 6.2 Run the `headless` preset build check to confirm core modules remain Qt-free, and verify the exit code is 0

## Workflow follow-up

- Split `openspec/specs/ui/spec.md` (currently 478 lines) into a concise index `openspec/specs/ui/spec.md` linking via relative Markdown hyperlinks to cohesive section files (`canvas.md`, `components-and-editing.md`, `window-and-library.md`, `instruments.md`, `plots.md`) when syncing/archiving so every document stays under 500 lines.
- Visually inspect the running desktop app to confirm dock dragging, toolbar icon clarity, tooltip text, `?` dialog positioning, and search/drag-and-drop ergonomics.
- Archive `component-library-gui` and open a pull request targeting `develop` once the developer approves the implementation.
