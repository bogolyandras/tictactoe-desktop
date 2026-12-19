# AGENTS.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

Desktop Tic-Tac-Toe (gomoku-style: a win needs 5 in a row, see `getNumberOfPositionsToCheck()` in `core/src/basetable.h`) on a configurable board, with a heuristic AI opponent. C++23, CMake (>= 3.31). There are no tests and no linter configured.

## Build

CMake projects; build dirs (`out/`, `cmake-build-*`, `build/`) are git-ignored.

```
cmake -S . -B build -G Ninja
cmake --build build
```

- `WIN32` builds `core` + `win32` (target `TicTacToeWin32`; links Direct2D and ComCtl32). MinGW is supported (`-municode`).
- `UNIX` builds `core` + `gtk4` (target `TicTacToeGtk4`); requires pkg-config packages `gtk4` and `gtkmm-4.0`.
- Cross-compile the Win32 app from Linux with `-DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.toolchain.cmake`.
- Single target: `cmake --build build --target TicTacToeCore`.

## Architecture

Three CMake subprojects; `core` is a static library (`TicTacToeCore`) that exports its `src/` as a public include dir, so frontends include headers like `"gamemodel.h"` and `"ai/heuristicai.h"` directly. Core has no UI dependencies; each frontend does its own rendering and input.

- **`core/`** – platform-independent logic:
  - `basetable.h`: `Position` and the template `TableLayoutBase<T>` (owns the `fields` array and bounds-checked `positionToIndex`). `Table` (game state, `FieldState`) and `Layout` (pixel geometry, cursor/mouse hover state) both derive from it, so they share the same fieldsX × fieldsY indexing.
  - `Table`: precomputes all winning line combinations (`getComboContainer()`), which the AI reuses.
  - `GameModel` (`gamemodel.h`): the single entry point frontends use. The human plays `Naught`; `placeHuman` places the mark then immediately runs the AI reply and returns a `GameOutcome`. `newGame`/`setHumanStarts` make the AI open when the human doesn't start.
  - `ai/`: `Ai` interface, `TableView` (an AI-side view of the table with `Mine`/`Theirs`/`Empty` perspective, decoupled from `Table`), and `HeuristicAi`, which tries every empty cell, scores the change in threat counts (`Threat`/`ThreatCombo`, by line length) over all winning combinations, sorts, and picks the best.
- **`win32/`** – Win32 + Direct2D frontend (`winmain.cxx` window proc, `mainwindowlogic.*` glue to `GameModel`/`Layout`, `D2BrushToolkit` drawing helpers, resources/manifest under `resource/`).
- **`gtk4/`** – GTK4/gtkmm frontend (`gtkmain.cxx`).

When changing game rules or AI, edit `core/` only; frontends should just call `GameModel` and render `Table` + `Layout`.
