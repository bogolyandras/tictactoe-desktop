# Game modes, configurable board and start screen

Goal: a start screen before the game, and three game modes instead of the fixed
5-in-a-row on 35x25:

| Mode          | Win length | Board                                   |
|---------------|-----------:|-----------------------------------------|
| 3 in a row    | 3          | fixed 3x3                               |
| 4 in a row    | 4          | configurable, default 15x15             |
| 5 in a row    | 5          | configurable, default 35x25 (as before) |

Decisions: the AI algorithm stays (greedy one-ply threat counting, no minimax for now).
"4 in a row" is the free-board gomoku style, **not** Connect Four (no gravity).
Valid rules: win length 3..5, each board side >= win length and <= 50 (`GameRules::validate()`).

## Status

| Phase | What                                              | State |
|-------|---------------------------------------------------|-------|
| 1     | Core: `GameRules`, runtime win length, smoke test | **done** |
| 2     | Shared start-screen setup logic (`GameSetup`)     | **done** |
| 3a    | win32 start screen                                | **done** |
| 3b    | Qt 6 start screen                                 | **done** (built; opens straight into 5 in a row; not yet checked by hand) |
| 3c    | GTK4 start screen                                 | **done** (built; opens straight into 5 in a row; not yet checked by hand) |
| 4     | Docs (`AGENTS.md`, About text)                    | **done** (AGENTS.md; the About text does not mention rules) |

## Phase 1 (done): what changed in core

- `core/src/gamerules.h`: `GameRules { width, height, winLength }`, presets
  `threeInARow()`, `fourInARow(w, h)`, `fiveInARow(w, h)`, `validate()` -> `std::optional<RulesError>`.
  Constants `MinWinLength` (3), `MaxWinLength` (5), `MaxBoardSide` (50).
- `WinLines(Grid, winLength)`: the win length is a runtime value. Rows are stored flat;
  use `lineCount()`, `line(id)` (a `std::span<const size_t>`), `winLength()`, `through(cell)`.
  `all()` and the `WinLength` constant are gone.
- `HeuristicAi`: unchanged algorithm. `ThreatHistogram` is sized by `MaxWinLength`;
  `ThreatProfile::isBetter(a, b, winLength)` compares from the actual win length down.
- `GameModel(GameRules, ai = nullptr)` (throws `std::invalid_argument` on invalid rules);
  `rules()` accessor. To change mode, **construct a new `GameModel`** (the frontends own it).
- `Board` needed no logic change (only `Line` is now a span).
- `core/tests/smoke.cxx` (`TicTacToeCoreSmoke`, ctest `core-smoke`, option `BUILD_TESTING_CORE`):
  row counts, rules validation, and random-human-vs-AI full games in six variants.
  Run: `cmake --build build && ctest --test-dir build`.

## Phase 2 (done): shared setup logic (core)

`core/src/gamesetup.h` (header-only, also has `winLengthOf(mode)`) so the frontends do not each re-implement clamping:

```cpp
enum class GameMode { ThreeInARow, FourInARow, FiveInARow };
struct GameSetup {
    GameMode mode = GameMode::FiveInARow;
    int width = 35, height = 25;     // ignored for ThreeInARow
    bool humanStarts = true;
    [[nodiscard]] GameRules rules() const;                 // always valid (clamps)
};
// Allowed board side range for a mode, for spinners: 3x3 -> {3,3}, 4 -> {4,50}, 5 -> {5,50}.
struct SideRange { int min, max; };
SideRange sideRange(GameMode);
// Default size when the user switches mode (3: 3x3, 4: 15x15, 5: 35x25).
GameSetup withMode(GameSetup, GameMode);
```

Keep it a plain value type with no UI dependency; add checks to the smoke test
(`rules()` of any setup validates; `withMode` resets the size).

## Phase 3: frontends

Common flow for every frontend: **Start screen -> Playing -> File > New returns to the start screen** (no separate "back to menu", no "I start" menu option, no quit confirmation).
The start screen has: mode choice (3 / 4 / 5 in a row), width and height numeric inputs
(hidden or disabled for 3 in a row, clamped to `sideRange`), a "human starts" option,
and a Start button. Start builds a fresh `GameModel(setup.rules())` and applies
`setHumanStarts`. Remove the `FieldsX`/`FieldsY` constants; derive window/size hints
from `model.rules()`. Remember the last `GameSetup` in memory (disk persistence is out of scope).
Mention the active mode in the status text / About dialog.

### 3a (done). win32 (`win32/src/`)
- `MainWindowLogic` gets a screen state (`StartScreen` / `Playing`) and holds the model as
  `std::unique_ptr<GameModel>` (it is a reference-member-free value today: `GameModel model`),
  recreated on Start; `GridGeometry` is rebuilt from the new grid.
- Prefer real child controls on the start screen (buttons, ComCtl32 up-down spinners): free
  keyboard focus and accessibility. File > New returns to the start screen.
- Direct2D redraw must handle "no board yet" (draw nothing or a backdrop).

### 3b (done). Qt 6 (`qt6/src/`)
- `startpage.{h,cxx}`: `StartPage` (3 radio buttons, width/height `QSpinBox`, hint label, "I start the game"
  checkbox, default Start button). It edits a `GameSetup` (`setup()` reads the controls, `setSetup()` fills them,
  a mode click uses `withMode`; spinner ranges and enabled state come from `sideRange`) and emits `startRequested`.
- `MainWindow`: central `QStackedWidget` (start page, board); toolbar "New" (Ctrl+N) shows the start page and is
  disabled there; the title shows the mode ("... - 4 in a row, 15 x 15"). The "I start" toolbar action is gone.
- `BoardWidget`: `model`/`geometry` are `unique_ptr`s, created by `startGame(GameSetup)`; all handlers
  tolerate "no model"; size hints come from the grid (15 x 15 fallback).
- Hungarian strings are in `translations/tictactoe_hu.ts`.

### 3c (done). GTK4 (`gtk4/src/`)
- `mainwindow.cxx`: a `GtkStack` with pages "start" (libadwaita `AdwComboRow`, two `AdwSpinRow`, `AdwSwitchRow`,
  suggested-action Start button as the default widget) and "game" (the board). Header-bar "New" button and
  `win.new` (Ctrl+N) go back to the start page and are disabled/hidden there. The "I start" toggle is gone.
- `boardwidget.cxx`: `model`/`geometry` are `unique_ptr`s, created by `board_widget_start(widget, GameSetup)`;
  the handlers tolerate "no model".

### Startup behaviour (Qt 6 and GTK4 only)
Unlike win32, Qt 6 and GTK4 skip the start screen on launch and open the default game (5 in a row, 35 x 25,
human starts); the start screen appears only after **New**. win32 still starts on the start screen.

## Out of scope / later
- Minimax or other stronger AI for 3x3 (the greedy AI blocks and wins but is not perfect).
- Connect Four style gravity (not wanted).
- Persisting the last setup to disk.

## Phase 3a (done): how win32 was built
- `startscreen.{h,cxx}`: `StartScreen` owns the child controls (3 radio buttons, width/height edit + up-down,
  hint text, "I start" checkbox, Start button), laid out centred and DPI-scaled; it edits a `GameSetup`
  (`read()` clamps through `GameSetup::rules()`, a mode click uses `withMode`).
- `MainWindowLogic`: `Screen { Start, Playing }`; `model`/`geometry` are `unique_ptr`s created on Start
  (`OnStartGame`) and destroyed on `OnBackToMenu`; the last `GameSetup` is remembered in memory.
  Window title shows the mode and size. Start screen is painted with GDI (COLOR_BTNFACE), the board with Direct2D.
- `winmain.cxx`: File > New (Ctrl+N) returns to the start screen and is greyed out there
  (`SyncMenu`); `IsDialogMessage` in the message loop gives Tab/Enter on the start screen
  (`DM_GETDEFID` -> Start); `WS_CLIPCHILDREN`; messages arriving during `WM_CREATE` are ignored until the logic exists.
- Gotchas found while testing: the exe needs MinGW's DLLs on PATH when run outside CLion; hiding the
  spinners must not be undone by `UDM_SETBUDDY` (it re-shows them), hence `StartScreen::m_visible`.

## Later changes and other docs
- win32 follow-up: the Options menu, "Back to menu" and the quit confirmation were removed;
  File > New (Ctrl+N) returns to the start screen, and "I start" lives only on the start screen.
  The same behaviour is required of the other frontends.
- Web port changes: [`WEB_PORT_GAME_MODES.md`](WEB_PORT_GAME_MODES.md) (addendum to `WEB_PORT.md`).
