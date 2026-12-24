# Proposal

## Why

The desktop window currently spreads all nineteen shipped components across five top-level menus in the header bar, pins the mouse-and-keyboard help text as a permanent right-hand dock that steals canvas space, and uses text-only controls for simulation playback and clearing. Moving components into a searchable, draggable library panel with symbol icons, collapsing help into a top-right `?` button that opens its own window, and switching toolbar controls to icon-only actions with tooltips makes the canvas clearer and faster to work in without adding dependencies.

## What Changes

- **BREAKING** Remove the five component menus (`Sources`, `Passives`, `Switches`, `Semiconductors`, `Instruments`) from the header menu bar and replace the `Component menus` requirement in `ui` with a dockable component library panel.
- Add a dockable `ComponentLibraryPanel` (`QDockWidget`), docked on the left by default, closable, movable to any dock area, and floatable, with a toggle icon button next to the main toolbar actions.
- Group the nineteen shipped components under the existing five collapsible categories (`Sources`, `Passives`, `Switches`, `Semiconductors`, `Instruments`), rendering each entry with an icon generated from its canvas symbol.
- Add a case-insensitive text search/filter input inside the library panel that filters components by display label and hides empty categories.
- Support both click-to-place and direct drag-and-drop from the library panel onto `SchematicCanvas` (snapped to the grid with a placement preview), disabled while the simulation is running or paused.
- Replace the permanent right-hand `Mouse and keys` dock with a `?` icon button in the top-right corner of the header that opens a separate non-modal help window reusing the existing gesture text (reusing and raising the same window when already open).
- Switch header toolbar actions (`Play`, `Pause`, `Stop`, `Clear`, library toggle, and help `?`) to icon-only buttons (`QPainter` vector icons matching the non-neon palette) with hover tooltips while preserving each action's accessible text.
- Persist dock and toolbar layout state (position, floating state, size, and library visibility) across launches using `QSettings` and `QMainWindow::saveState()` / `restoreState()` without polluting user settings during automated tests.
- Replace `modules/ui/tests/ComponentMenuTests.cpp` menu assertions with tests covering the component library panel, filtering, drag-and-drop, help window, toolbar icons, and layout persistence (developer-approved replacement).
- Plan the split of `openspec/specs/ui/spec.md` (currently 478 lines) into hyperlinked section files when syncing/archiving so every document stays under the 500-line limit.

### Out of Scope

- Changing `specs/schemas/`, `session`, `contracts`, `library`, `schematic`, or `sim` behavior.
- Adding custom/user-defined component creation, favorites, or recent-components sections in the library.
- Changing canvas symbol geometry or colors (`SymbolDrawings.cpp`, `NetColors.cpp`), or introducing neon colors.
- Persisting full window geometry, open instrument panels, or the last opened circuit file.
- External icon packs, SVG asset pipelines, or any third-party dependencies.

## Capabilities

### New Capabilities

None. All behavior belongs to the existing `ui` module capability.

### Modified Capabilities

- `ui`: Replace `Component menus` with a dockable, searchable, drag-and-drop `Component library` panel with symbol icons; replace the fixed right-hand gesture dock with a top-right `?` help window trigger; require icon-only toolbar controls with hover tooltips (including `Clear` and library toggle) and layout persistence.

## Impact

- **Code**: `modules/ui` (`MainWindow`, `SchematicCanvas`, new focused UI helpers/widgets for the library panel, vector icon rendering, and help dialog), `apps/zener/main.cpp` (only if setting organization/application identity for `QSettings`), and `modules/ui/CMakeLists.txt`.
- **Tests**: Replace `modules/ui/tests/ComponentMenuTests.cpp` (approved by the developer) and add focused tests for filtering, drag-and-drop, help dialog behavior, icons/tooltips, and isolated layout persistence.
- **Specs**: Delta spec in `openspec/changes/component-library-gui/specs/ui/spec.md`; main `openspec/specs/ui/spec.md` split into linked section files during sync/archive to respect the 500-line cap.
- **Dependencies**: None. Uses existing Qt 6 (`Qt6::Widgets`) APIs only.
