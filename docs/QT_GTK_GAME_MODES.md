# Qt 6 and GTK4: game modes and start screen (handoff)

The core and the win32 frontend are done and verified; Qt 6 and GTK4 are **not** (they only got a one-line
constructor change so they keep compiling with the old 35 x 25, 5-in-a-row behaviour, and **were never built** on the
machine where the core work was done). This is the focused task list for a later agent. Background: [`GAME_MODES_PLAN.md`](GAME_MODES_PLAN.md).
Reference implementation of the flow: `win32/src/startscreen.*`, `win32/src/mainwindowlogic.*`.

## What core gives you (no core changes needed)
```cpp
#include <gamesetup.h>   // GameMode, GameSetup, SideRange, sideRange(mode), winLengthOf(mode), withMode(setup, mode)
#include <gamemodel.h>   // GameModel(GameRules, ai = nullptr) throws std::invalid_argument on invalid rules
```
- `GameSetup { mode, width, height, humanStarts }`; `setup.rules()` always returns valid `GameRules` (clamps the size).
- `sideRange(mode)`: 3 -> {3,3}, 4 -> {4,50}, 5 -> {5,50}. Use it for spinner ranges; disable the size inputs when min == max.
- `withMode(setup, mode)`: switches mode and resets the size to 3x3 / 15x15 / 35x25 (keeps `humanStarts`).
- `GameModel` is **not reassignable**: to start a game build a new one (`unique_ptr`/`optional`), then
  `model->setHumanStarts(setup.humanStarts)` (the AI opens if the human does not start) and show the result with the existing `handleResult`.
- `GridGeometry` is built from `model->board().grid()`; rebuild it with the model.

## Required behaviour (same as win32)
1. App starts on a **start screen**, not the board.
2. Start screen: mode choice (3 / 4 / 5 in a row), width and height (clamped; disabled for 3 in a row, with a hint
   "The board is always 3 x 3." / "Board side: N to 50 cells."), checkbox "I start the game" (default on), **Start** button (default action / Enter).
3. Clicking another mode applies `withMode` and updates the spinners and hint.
4. Start: `setup = read controls`, `GameModel(setup.rules())`, `setHumanStarts`, show the board. The window/widget title or a status text shows the mode: "4 in a row, 15 x 15".
5. **New** (menu/toolbar/Ctrl+N) goes back to the start screen (it no longer restarts the same game). It is disabled/hidden on the start screen.
6. The last `GameSetup` is remembered in memory and pre-fills the start screen.
7. **Remove** the "I start" toolbar toggle/option (it is now the start-screen checkbox) and any quit confirmation.
8. Remove `FieldsX` / `FieldsY`; size hints come from the current grid.

## Qt 6 (`qt6/src/`)
- Build check: needs Qt 6 Widgets + LinguistTools (`cmake -S . -B build`, target `TicTacToeQt`).
- `MainWindow`: central widget becomes a `QStackedWidget` with a new `StartPage` (QWidget: `QRadioButton` x3 or a `QComboBox`,
  two `QSpinBox`, `QCheckBox`, default `QPushButton` Start) and the existing `BoardWidget`. Emit a `startRequested(GameSetup)` signal.
- `BoardWidget` (`boardwidget.h/.cxx`): it owns `GameModel m_model` and `GridGeometry m_geometry` by value, constructed in the
  ctor with `GameRules::fiveInARow(FieldsX, FieldsY)`. Change them to `std::unique_ptr` (or `std::optional`) and add
  `void startGame(const GameSetup&)` which builds the model + geometry, applies `setHumanStarts`, calls `updateGeometry()`/`update()`.
  Guard paint, mouse, key and resize handlers against "no model" (the widget is not visible on the start page but resize events still arrive).
  `sizeHint()` / `minimumSizeHint()` use the grid (`width * 25`, `width * 10`), with a sensible fallback when there is no model. Drop `humanStarts()`/`setHumanStarts()` on the widget and the toolbar action `I &start`.
- Toolbar: "New" -> show the start page (`setCurrentWidget`), disabled while it is shown. `boardpainter.*` needs no change.
- Spinners: `setRange(r.min, r.max)` from `sideRange(mode)`, `setEnabled(r.min != r.max)`.
- Strings use `tr()`. Add Hungarian entries to `qt6/translations/tictactoe_hu.ts` (`cmake --build build --target update_translations`, then fill the `unfinished` ones). Strings: "New game", "3 in a row (3 x 3 board)", "4 in a row", "5 in a row", "Width:", "Height:", "I start the game", "Start", the two hints, the mode status text.
- Update the About text only if it mentions rules.

## GTK4 + libadwaita (`gtk4/src/`)
- Build check: Linux with `gtk4 >= 4.14`, `libadwaita-1 >= 1.5` (not buildable on Windows). Plain C API from C++; follow `glibutil.h` and `gtk4/PLAN.md`.
- `mainwindow.cxx`: put a `GtkStack` (or `AdwNavigationView`) in the window: page "start" and page "game" (the board).
  Start page: `AdwPreferencesGroup` with an `AdwComboRow` (mode), two `AdwSpinRow` (width, height; `adw_spin_row_set_range` from `sideRange`, `gtk_widget_set_sensitive` false for 3 in a row), an `AdwSwitchRow` "I start the game", and a suggested-action "Start" button (`gtk_window_set_default_widget` so Enter works).
- `boardwidget.cxx`: `struct BoardState { GameModel model{ GameRules::fiveInARow(FieldsX, FieldsY) }; GridGeometry geometry{ model.board().grid() }; ... }`.
  Change both to `std::unique_ptr` and add a public `board_widget_start(BoardWidget*, const GameSetup&)` (declare in `boardwidget.h`) that replaces them,
  applies `setHumanStarts`, then `gtk_widget_queue_resize` + `queue_draw`. Guard snapshot/click/key/motion handlers against a null model.
  `board_widget_measure` currently uses `FieldsX/FieldsY`: use the grid size (and a small default without a model).
  Remove `board_widget_new_game`, `board_widget_set_human_starts`, `board_widget_human_starts` and the toggle button in the header bar (`mainwindow.cxx` around the `startToggle`).
- Header bar: "New" button/action (`win.new`, Ctrl+N) switches the stack to the start page; hide or disable it there. Keep the About action.
- Keep the Flatpak/Qt/GTK packaging files untouched unless a new source file needs adding to a CMake list (new files: add to the target in `qt6/CMakeLists.txt` / `gtk4/CMakeLists.txt`).

## Verify (each frontend, on a machine that can build it)
- `ctest --test-dir build` (core smoke test still passes).
- Manual: start each mode; 3 x 3 has disabled size inputs; 4 in a row 15 x 15 and a custom size such as 30 x 8; 5 in a row 35 x 25 and 5 x 5; typing 3 into a 4-in-a-row width clamps to 4 on Start; "I start" unchecked makes the AI open; win/lose/draw dialogs still appear; **New** returns to the start screen with the previous choices; closing the window quits without a prompt.
- Update the status table in `GAME_MODES_PLAN.md` (3b / 3c) and mention the frontend in `AGENTS.md` if the file list changed.
