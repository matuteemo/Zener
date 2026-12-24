# Design

## Context

See [proposal.md](proposal.md) for motivation and scope. Currently `MainWindow` builds five top-level `QMenu` entries in `menuBar()`, two text-only toolbars (`Simulation` and `Circuit`), a bottom `Signal` dock, and a fixed right-hand `Mouse and keys` dock. Every shipped component already has a canvas drawing function and lead geometry in `modules/ui/src/Symbols.cpp` and `modules/ui/src/SymbolDrawings.cpp`, and `SchematicCanvas` already handles grid snapping (`gridPointAt`), previews (`drawComponentPreview`), and `PlaceComponent` emission.

`openspec/specs/ui/spec.md` is currently 478 lines, near the 500-line document limit defined in `AGENTS.md`.

## Goals / Non-Goals

**Goals:**
- Keep `modules/ui` cleanly decomposed into small, single-purpose files (`ComponentLibraryPanel`, `UiIcons`, `HelpDialog`) following existing module encapsulation rules.
- Reuse `symbolOf()` and `drawSymbolBody()` directly so library icons match canvas symbols pixel-for-pixel in shape without external assets.
- Preserve existing `QAction::text()` values (`Play`, `Pause`, `Stop`, `Clear`, component display names) so accessibility and existing `MainWindowTests` keep working without unrelated churn.
- Keep persistence deterministic and testable without touching `~/.config` during unit tests.
- Split the durable `ui` specification into hyperlinked sections when syncing/archiving so no spec file exceeds 500 lines.

**Non-Goals:**
- Introducing new third-party dependencies or SVG/icon asset pipelines.
- Refactoring `SymbolDrawings.cpp`, `NetColors.cpp`, or `CircuitPainter.cpp` drawing rules.
- Changing `session`, `contracts`, `library`, `schematic`, or `sim`.

## Architecture

```mermaid
flowchart TD
    Header["Header QToolBar (icon-only + tooltips)"]
    LibToggle["Library Toggle Action"]
    SimActions["Play / Pause / Stop / Clear"]
    HelpBtn["Help '?' Action (top-right)"]
    LibDock["ComponentLibraryPanel (QDockWidget)"]
    Search["Search QLineEdit (filter)"]
    Tree["QTreeWidget (5 categories, 19 items)"]
    Icons["UiIcons (QPainter + Symbols)"]
    HelpWin["HelpDialog (non-modal QDialog)"]
    Canvas["SchematicCanvas (click + drag/drop)"]
    Settings["QSettings Layout State"]
    Session["zener::session::ISession"]

    Header --> LibToggle
    Header --> SimActions
    Header --> HelpBtn
    LibToggle --> LibDock
    HelpBtn --> HelpWin
    LibDock --> Search
    LibDock --> Tree
    Icons --> Tree
    Icons --> Header
    Tree -->|"click: startPlacement"| Canvas
    Tree -->|"drag: application/x-zener-component"| Canvas
    Canvas -->|"PlaceComponent command"| Session
    SimActions -->|"commands"| Session
    Settings <-->|"saveState / restoreState"| LibDock
```

## Decisions

1. **Reuse `Symbols` via `QPainter` for component icons (`UiIcons`)**
   - Render each component's symbol (leads + `drawSymbolBody`) into a square pixmap (`devicePixelRatio`-aware, centered using the union of `symbol.body` and lead endpoints with a small margin) using the existing dark slate stroke (`#2f343b`).
   - Draw crisp vector toolbar icons (`play`, `pause`, `stop`, `clear`, `library`, `help`) with `QPainter` in the same restrained non-neon palette (e.g., muted sage/slate/terracotta accents for playback states if desired, or unified `#2f343b` line/fill style matching the light canvas aesthetic).
   - *Alternative considered*: `QStyle::standardIcon` (`SP_MediaPlay`, etc.) — rejected because appearance varies widely across OS themes and lacks icons matching Zener's custom components and `Clear`/`Library` actions.

2. **Single icon-only header toolbar, removing the component menu bar**
   - Remove the five `QMenu` entries from `menuBar()` and combine library toggle, `Play`, `Pause`, `Stop`, `Clear`, an expanding spacer widget, and the `?` help button in one `QToolBar` with `Qt::ToolButtonIconOnly` and explicit tooltips.
   - Keep `QAction::setText(...)` populated (e.g. `"Play"`, `"Pause"`, `"Stop"`, `"Clear"`, `"Components"`, `"Help"`) so keyboard accessibility, screen readers, and `MainWindowFixture::trigger(...)` keep matching by action name.
   - Keep each component backed by a `QAction` registered on the library panel/window so existing tests like `MainWindowTests::PlacedComponentGoesThroughTheSession` (`trigger("Resistor")`) remain intact without changing test behavior.
   - *Alternative considered*: Keeping a `menuBar()` solely for a right corner `?` widget — rejected because an otherwise empty menu bar wastes vertical space.

3. **`ComponentLibraryPanel` as a `QDockWidget` wrapping a search box and `QTreeWidget`**
   - Default area: `Qt::LeftDockWidgetArea`, features: `DockWidgetClosable | DockWidgetMovable | DockWidgetFloatable`, stable `objectName("componentLibraryDock")`.
   - Top `QLineEdit` with `setClearButtonEnabled(true)` and placeholder `"Search components..."`. Filtering performs case-insensitive substring matching on the component display label and hides category items with zero visible children.
   - `QTreeWidget` with hidden header, 5 expanded top-level category items (`Sources`, `Passives`, `Switches`, `Semiconductors`, `Instruments`), and 19 child items holding the `libraryId` in `Qt::UserRole`.
   - Subclass or install a tiny drag handler so dragging an enabled component item starts a `QDrag` carrying `QMimeData` with MIME type `"application/x-zener-component"` and UTF-8 `libraryId` bytes, plus the symbol icon as drag pixmap.
   - Expose `toggleViewAction()` directly to the header toolbar, styled with the library icon and tooltip.
   - Disable the tree/items (and clear active drag acceptance) while simulation is `Running` or `Paused`.
   - *Alternative considered*: `QToolBox` with `QToolButton` rows — rejected because `QToolBox` only shows one category expanded at a time, making cross-category browsing and search results awkward.

4. **Direct drag-and-drop on `SchematicCanvas`**
   - Enable `setAcceptDrops(true)` on `SchematicCanvas`.
   - Add `dragEnterEvent`, `dragMoveEvent`, `dragLeaveEvent`, and `dropEvent` handling `"application/x-zener-component"`.
   - Reject drags when `isSimulating()` or when the MIME payload is empty.
   - During `dragMoveEvent`, store a temporary drag preview (`libraryId` + snapped grid point) and render it using the existing `CircuitPainter::drawComponentPreview` so drag feedback matches click-to-place feedback.
   - On `dropEvent`, clear preview state, emit the same `PlaceComponent` command as `placeAt(gridPointAt(event->position()))` (rotation `0`, automatic reference, new UUID), and call `setFocus()`.

5. **Non-modal `HelpDialog`**
   - Replace `addGesturePanel()`'s `QDockWidget("Mouse and keys")` with a lazily created `QPointer<QDialog>` (`"Mouse and keys"`), parented to `MainWindow`, displaying the existing `gestures` constant inside a read-only padded widget.
   - Triggering `?` creates the dialog if null, calls `show()`, `raise()`, and `activateWindow()`.
   - Because `add-wire-editing` updates `gestures` in the working tree, reusing the single `gestures` constant preserves every line.

6. **Layout persistence via `QSettings` and `saveState()` / `restoreState()`**
   - Assign stable `objectName` values to `MainWindow`'s header toolbar (`"mainToolBar"`), `ComponentLibraryPanel` (`"componentLibraryDock"`), and signal dock (`"signalDock"`).
   - Provide `saveLayoutState(QSettings&)` and `restoreLayoutState(QSettings&)` (or an optional `QSettings` path/pointer) on `MainWindow`, and call them from `MainWindow`'s `closeEvent` / constructor (or `apps/zener/main.cpp` using `QCoreApplication` organization/application names `"Zener"`). Keeping `QSettings` passed cleanly at wiring time guarantees unit tests use a `QTemporaryDir` INI file and never pollute user settings.
   - Guard `restoreState()` with a version constant (`layoutStateVersion = 1`) so future layout changes degrade gracefully to defaults.

7. **Splitting `openspec/specs/ui/spec.md` on sync/archive**
   - Because `openspec/specs/ui/spec.md` is 478 lines, adding the delta requirements would exceed the 500-line cap.
   - When syncing/archiving this change, split `openspec/specs/ui/` into a concise index `spec.md` linking via relative Markdown hyperlinks to cohesive section files (for example: `canvas.md`, `components-and-editing.md`, `window-and-library.md`, `instruments.md`, `plots.md`). Every file stays well under 500 lines.

## Risks / Trade-offs

- **Working tree overlap with `feat/add-wire-editing`** -> Do not implement on top of uncommitted `add-wire-editing` changes. Branch from `develop` once the previous change is landed or cleanly separated.
- **`ComponentMenuTests.cpp` replacement** -> Existing menu tests assert `QMenu` titles; the developer explicitly approved replacing them with library panel tests. Still follow the test-first approval gate in `tasks.md` before changing production code.
- **Qt `QOpenGLWidget` drag/drop in `offscreen` tests** -> Synthesizing `QDragEnterEvent`, `QDragMoveEvent`, and `QDropEvent` via `QCoreApplication::sendEvent` works cleanly in headless `offscreen` mode without relying on the platform window manager's drag loop.
- **Small symbol icons (e.g., `op_amp`, `multimeter`, `ground`)** -> Normalizing each icon transform from the union of `symbol.body` and lead endpoints ensures consistent visual padding across all nineteen components.
- **`QSettings` pollution across test runs** -> Injecting/scoping `QSettings` to a temporary INI file in tests avoids leaking state into the developer's desktop config.
