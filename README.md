# TicTacToe - Desktop platform

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/screenshots/tictactoe-big-dark.png">
  <source media="(prefers-color-scheme: light)" srcset="docs/screenshots/tictactoe-big-light.png">
  <img alt="A finished five-in-a-row game on a 15 x 12 board" src="docs/screenshots/tictactoe-big-light.png">
</picture>

Tic-Tac-Toe in the gomoku style, with a heuristic AI opponent. Pick the rules on the start screen:
3 in a row on 3x3, or 4 / 5 in a row on a board of your choice.

One platform-independent C++23 core, several native frontends:

| Frontend | Target | Platforms |
| --- | --- | --- |
| Win32 + Direct2D | `TicTacToeWin32` | Windows |
| GTK4 + libadwaita | `TicTacToeGtk4` | Linux |
| Qt 6 Widgets | `TicTacToeQt` | Linux, Windows, macOS |
| Terminal | `TicTacToeTui` | Windows 10+, Linux, macOS |

## Build

Requires CMake 3.31 or newer and a C++23 compiler.

```
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build
```

Frontends are picked by platform and available libraries. Disable the optional ones with
`-DBUILD_QT6=OFF` or `-DBUILD_TUI=OFF`. GTK4 needs `gtk4` (>= 4.14) and `libadwaita-1` (>= 1.5).

## Layout

- `core/` - rules, board, AI and `GameModel`, with no UI dependencies
- `win32/`, `gtk4/`, `qt6/`, `tui/` - the frontends
- `packaging/` - RPM and Debian/Ubuntu packaging
