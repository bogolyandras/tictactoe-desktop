# GTK4 frontend plan

Port of the Win32 frontend to GTK4 + libadwaita. Game logic stays in `core/`; this frontend only calls
`GameModel`, reads `GameModel::board()` and lays out with `GridGeometry`.

## Decisions

- **Plain C API from C++**, not gtkmm. libadwaita has no maintained C++ wrapper, and the C API is always
  complete. Contain GObject refcounting with a `unique_ptr` deleter around `g_object_unref`, and connect
  signals through a small lambda trampoline.
- **Drawing with GSK** (a custom widget's `snapshot` vfunc), not Cairo: GPU rendering, a good base for
  animations later.
- **Requirements:** GTK >= 4.14 (`GskPath`/`GskStroke` for strokes), libadwaita >= 1.5 (`AdwAlertDialog`).
  Dev machine has GTK 4.24 and libadwaita 1.10.

## Files (`gtk4/src/`)

| File | Role |
|---|---|
| `gtkmain.cxx` | `AdwApplication`, creates the window. |
| `mainwindow.{h,cxx}` | `AdwApplicationWindow` + `AdwHeaderBar` (New, "I start"), hosts the board. |
| `boardwidget.{h,cxx}` | `GtkWidget` subclass: owns `GameModel` + `GridGeometry`, overrides `snapshot`, `measure`, `size_allocate`, handles input. The only GObject subclass boilerplate. |

## Painting (`BoardWidget::snapshot`)

Same layers as `MainWindowLogic::OnPaint` in `win32/`:

1. Background: `gtk_snapshot_append_color`.
2. Cell fills (normal / hover / winning): coloured rects.
3. Grid lines: 1px coloured rects snapped to the pixel grid.
4. Marks: naught = stroked circle path, cross = two round-capped lines (`GskStroke`).
5. Rings: last move, hover and keyboard cursor; the last-move ring moves one ring width inward when it
   shares a cell with hover/cursor.

Colours come from a light/dark theme struct, selected from `AdwStyleManager`.

## Input and glue

- `GtkEventControllerMotion` + `GtkGestureClick` -> `GridGeometry::onMouseMove` / `hovered` -> `placeHuman`.
- `GtkEventControllerKey`: arrows move the cursor, Enter/Space places. A mouse click hides the cursor; the
  first key press only shows it again.
- Size changes -> `GridGeometry::changeSize`; any state change -> `gtk_widget_queue_draw`.
- Results follow Win32's `handleResult`: rejected human moves are ignored; AI faults and game outcomes
  (won / lost / draw) are shown in an `AdwAlertDialog`.
- Board size is 35x25, like Win32. No "really quit?" prompt on close.

## Steps

1. CMake (`pkg_check_modules(... gtk4>=4.14 libadwaita-1>=1.5)`, drop gtkmm) + empty `AdwApplicationWindow`.
2. `BoardWidget` painting only (grid + marks).
3. Mouse and keyboard input wired to the model.
4. Header bar, New, "I start", dialogs.
5. Dark mode, app icon (`tictactoe-icon.svg`), update `AGENTS.md`.
