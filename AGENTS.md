# AGENTS.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

Desktop Tic-Tac-Toe (gomoku-style) with a heuristic AI opponent and selectable rules: 3 in a row on 3x3, or 4 / 5 in a row on a configurable board (`GameRules` in `core/src/gamerules.h`). C++23, CMake (>= 3.31). Tests (`ctest --test-dir <build>`): a core smoke test (`TicTacToeCoreSmoke`) and the terminal frontend tests (`TicTacToeTuiTest`); no linter is configured.

## Build

CMake projects; build dirs (`out/`, `cmake-build-*`, `build/`) are git-ignored.

```
cmake -S . -B build -G Ninja
cmake --build build
```

- `WIN32` builds `core` + `win32` (target `TicTacToeWin32`; links Direct2D and ComCtl32). MinGW is supported (`-municode`).
- `UNIX` builds `core` + `gtk4` (target `TicTacToeGtk4`); requires pkg-config packages `gtk4` (>= 4.14) and `libadwaita-1` (>= 1.5).
- Cross-compile the Win32 app from Linux with `-DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.toolchain.cmake`.
- Qt 6 Widgets frontend (target `TicTacToeQt`, binary `tictactoe-qt`) builds on Linux, Windows and macOS when `find_package(Qt6 COMPONENTS Widgets LinguistTools)` succeeds; disable with `-DBUILD_QT6=OFF`. `cmake --build build --target update_translations` refreshes `qt6/translations/*.ts`.
- Terminal frontend (target `TicTacToeTui`, binary `tictactoe-tui`, no dependencies) builds on Windows 10 (1809)+, Linux and macOS; disable with `-DBUILD_TUI=OFF`. MinGW needs `-municode` for its `wmain` (set in `tui/CMakeLists.txt`).
- Single target: `cmake --build build --target TicTacToeCore`.

## Architecture

Five CMake subprojects; `core` is a static library (`TicTacToeCore`) that exports its `src/` as a public include dir, so frontends include headers like `"gamemodel.h"` and `"ai/heuristicai.h"` directly. Core has no UI dependencies; each frontend does its own rendering and input.

- **`core/`** – platform-independent logic. Three independent state holders, linked only by `Move` events:
  - `grid.h`: `Position`, `Mark`/`Cell`, `Move`, `Grid` (dimensions + row-major indexing).
  - `gamerules.h`: `GameRules` (width, height, win length 3..5) with presets and `validate()`; the single definition of a game variant.
  - `winlines.h`: `WinLines`, every possible winning row (of `GameRules::winLength`) plus the rows through each cell; depends only on the grid and win length, built once and shared immutably.
  - `board.h`: `Board`, the rules authority: cells, move history, status, `place(Move)`. Knows nothing about the AI or the UI.
  - `ai/ai.h`: `Ai` is stateful and keeps its own representation; `newGame(lines, side)`, then `play(opponentMove)` reports the opponent's move and returns the answer (the AI applies its own answer to itself). `HeuristicAi` keeps per-row mark counters and scores only the rows through each candidate.
  - The UI keeps no copy of the game: frontends draw straight from `GameModel::board()` (const) — `cellAt`, `lastMove`, `isWinningCell` — and use `TurnResult` only for the new moves and the outcome.
  - `gridgeometry.h`: `GridGeometry`, pixel geometry, keyboard cursor and mouse hover; knows nothing about the game.
  - `GameModel` (`gamemodel.h`, constructed from a `GameRules`; to change variant make a new model): the single entry point frontends use and the only code that moves information between `Board` and `Ai`. The human plays `Naught`; `placeHuman` places the mark, lets the AI answer and returns a `TurnResult` (the new moves, outcome, winning cells). If the AI fails or answers with a move the board rejects, the model is *faulted*: it returns a `GameError` (`AiFailed`/`AiInvalidMove`, with position, cause and move number; see `describe()`) until `newGame()`.
- **`win32/`** – Win32 + Direct2D frontend (`winmain.cxx` window proc, `startscreen.*` start-screen child controls editing a `GameSetup`, `mainwindowlogic.*` glue to `GameModel`/`GridGeometry` with a Start/Playing screen state, `D2BrushToolkit` drawing helpers, resources/manifest under `resource/`).
- **`gtk4/`** – GTK4 + libadwaita frontend, plain C API from C++ (see `gtk4/PLAN.md`): `gtkmain.cxx` (app), `mainwindow.*` (window, header bar, `GtkStack` with the start page and the board), `boardwidget.*` (GObject widget that owns `GameModel`/`GridGeometry`, paints with GSK, handles input), `glibutil.h` (signal/refcount helpers).
- **`qt6/`** – Qt 6 Widgets frontend: `main.cxx` (app, translators), `mainwindow.*` (toolbar, stacked start/board pages), `startpage.*` (start screen editing a `GameSetup`), `boardwidget.*` (QWidget that owns `GameModel`/`GridGeometry`, handles input), `boardpainter.*` (`paintBoard()`: all drawing through a `QPainter`, kept apart from the widget so a GPU renderer can replace it later). Strings use `tr()`; Hungarian in `translations/tictactoe_hu.ts`.
- **`tui/`** – terminal frontend, hand-rolled VT escape sequences, identical on Windows 10+ and POSIX terminals. Everything is platform independent except `terminal_win32.cxx` / `terminal_posix.cxx` (the only files that include OS headers) and the entry points `entry_win32.cxx` (`wmain`) / `entry_posix.cxx` (`main`); CMake picks them by platform. `terminal.h` is the seam: abstract `Terminal` (`size`, `write` UTF-8 + VT, `poll` for `Event`s: key, mouse, resize, closed) plus `makeTerminal()`; `BufferedTerminal` implements `poll` once on top of a backend `waitForInput`, and `InputParser` turns the byte stream (Windows delivers the same one with VT input on) into events. `Screen` is a cell buffer, `Presenter` diffs frames into escape sequences, `TuiApp` is the whole frontend as a state machine (menu editing a `GameSetup`, then the game; draws straight from `model->board()`), `runApp(Terminal&, Appearance)` the loop. Colors are fixed RGB from `theme.h` (`Theme::dark()`/`light()`, picked by `--theme`, auto = `COLORFGBG`, else dark) and every cell gets an explicit background, so the terminal's own palette never shows; `Presenter` downgrades to xterm-256 with `--colors 256` (macOS Terminal.app). On MinGW the exe links libgcc/libstdc++ statically and the build copies `libwinpthread-1.dll` next to it. Character cells are twice as high as wide, so `GridGeometry` runs in a virtual square space (x = columns * cellHeight, y = rows * cellWidth); see `TuiApp::relayout`. Tests (`tests/tuitest.cxx`) use `FakeTerminal`, which also interprets the output, so they check what the user would see.

Game flow in every frontend: a start screen edits a `GameSetup` (`core/src/gamesetup.h`: mode, board size, who starts); Start builds a new `GameModel(setup.rules())`, and **New** (Ctrl+N) returns to the start screen (disabled there). The last setup is kept in memory. win32 launches on the start screen; Qt 6 and GTK4 launch straight into the default game (5 in a row, 35 x 25, human starts).

When changing game rules or AI, edit `core/` only; frontends should just call `GameModel` and draw `model.board()` with `GridGeometry`.
