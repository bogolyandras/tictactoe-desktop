# Web port: game modes (3 / 4 / 5 in a row) and the start screen

Addendum to [`WEB_PORT.md`](WEB_PORT.md). That guide describes the original fixed game (5 in a row,
35 x 25). The desktop core now supports three modes with a configurable board; this file lists
exactly what to change in the web port. Background and decisions: [`GAME_MODES_PLAN.md`](GAME_MODES_PLAN.md).
The reference implementation is the C++ core (`core/src/gamerules.h`, `gamesetup.h`, `winlines.*`,
`ai/heuristicai.*`, `gamemodel.*`) and the smoke test `core/tests/smoke.cxx`.

## 1. Modes

| Mode | Win length | Board | Default |
|------|-----------|-------|---------|
| 3 in a row | 3 | fixed 3 x 3 | 3 x 3 |
| 4 in a row | 4 | each side 4..50 | 15 x 15 |
| 5 in a row | 5 | each side 5..50 | 35 x 25 |

Free-board gomoku style for every mode. There is **no** Connect-Four gravity: any empty cell may be played.
Win length is always 3..5 (`MIN_WIN_LENGTH`, `MAX_WIN_LENGTH`), a side is at least the win length and at most `MAX_BOARD_SIDE = 50`.

## 2. Core changes (TypeScript)

### gamerules.ts (new)
```ts
export const MIN_WIN_LENGTH = 3, MAX_WIN_LENGTH = 5, MAX_BOARD_SIDE = 50;
export interface GameRules { width: number; height: number; winLength: number }
export type RulesError = "WinLengthOutOfRange" | "BoardTooSmall" | "BoardTooLarge";
export const threeInARow = (): GameRules => ({ width: 3, height: 3, winLength: 3 });
export const fourInARow  = (w = 15, h = 15): GameRules => ({ width: w, height: h, winLength: 4 });
export const fiveInARow  = (w = 35, h = 25): GameRules => ({ width: w, height: h, winLength: 5 });
// undefined when playable. Check in this order:
export function validate(r: GameRules): RulesError | undefined   // winLength outside 3..5 -> WinLengthOutOfRange;
                                                                 // width or height < winLength -> BoardTooSmall;
                                                                 // either side > 50 -> BoardTooLarge
```

### winlines.ts
Replace the `WIN_LENGTH = 5` constant by a constructor argument: `new WinLines(grid, winLength)`
(throw if outside 3..5). For every cell and direction `[(1,0),(0,1),(1,1),(-1,1)]`, record the line when
`start + (winLength-1)*dir` is inside the grid. Expose `winLength`, `lineCount`, `line(id)`, `through(cellIndex)`.
Sanity counts: 3x3/3 -> 8 lines, 4x4/4 -> 10, 5x5/5 -> 12.

### ai/heuristicai.ts
The algorithm is **unchanged**. Only the constants go runtime:
- `ThreatHistogram` is still sized for the maximum: length `MAX_WIN_LENGTH + 1` (6) for every mode.
- `isBetter(a, b, winLength)` starts the loop at the actual `winLength` (`for k = winLength down to 0`).
  Slots above the win length are always 0, so this is equivalent to scanning all of them.
- `play` reads `lines.winLength` once and passes it to both `isBetter` calls (the "strictly better" test
  and the tie test). Line arrays are sized from `lines.lineCount`.

### gamemodel.ts
- Constructor takes rules: `new GameModel(rules: GameRules, ai?)`. Throw (`Error("invalid game rules")`) when `validate(rules)` is not undefined.
- `rules` getter. Build `Grid(rules.width, rules.height)` and `WinLines(grid, rules.winLength)`.
- **A model is never re-configured.** To change mode or size create a new `GameModel` (in Solid: a signal holding `GameModel | undefined`).

### gamesetup.ts (new, mirrors `core/src/gamesetup.h`)
```ts
export type GameMode = "three" | "four" | "five";
export interface GameSetup { mode: GameMode; width: number; height: number; humanStarts: boolean }
export const winLengthOf = (m: GameMode) => ({ three: 3, four: 4, five: 5 })[m];
export const sideRange = (m: GameMode) => m === "three" ? { min: 3, max: 3 } : { min: winLengthOf(m), max: 50 };
export function rules(s: GameSetup): GameRules      // always valid: clamp width and height into sideRange(mode); winLength = winLengthOf(mode)
export function withMode(s: GameSetup, m: GameMode): GameSetup  // set mode, reset size to 3x3 / 15x15 / 35x25, keep humanStarts
```
`rules()` must also cope with `NaN`/empty input from a text field (treat as the mode's default or the previous value) and non-integers (round).

## 3. UI: start screen

Flow: **Start screen -> Playing -> "New" returns to the start screen.** (The desktop app has no separate
"back to menu" and no "I start" menu option any more: who starts is a start-screen checkbox only.)

Start screen (a plain `<form>`; native controls give keyboard and screen-reader support for free):
- `<fieldset>` + `<legend>New game`, three radios (`name="mode"`): "3 in a row (3 x 3 board)", "4 in a row", "5 in a row".
- Two `<input type="number">` (width, height) with `min`/`max` from `sideRange(mode)`, `step=1`; **disabled** for 3 in a row. A hint line: "The board is always 3 x 3." or "Board side: 4 to 50 cells."
- Checkbox "I start the game" (default checked).
- Submit button "Start" (default button, so Enter submits).
- Changing the mode radio applies `withMode` (size resets to that mode's default) and updates the inputs.
- On submit: read the form into a `GameSetup`, store it (in memory; optionally `localStorage`), call `rules()`
  (this clamps, and the inputs are rewritten to the clamped values), build `new GameModel(rules)`, call
  `model.setHumanStarts(setup.humanStarts)` (the AI opens when the human does not start), switch to the board view.
- Remember the last setup in a signal so returning to the start screen shows the previous choices.

Board view:
- The CSS grid column/row counts come from `model.rules` (`--cols`, `--rows` custom properties), not constants.
  Remove every hard-coded 35 / 25. Size cells so the whole board fits: `min(100vw / cols, available height / rows)`;
  3 x 3 will have very large cells, so cap the cell size (e.g. 96 px) and centre the board.
- Header/toolbar: a "New" button (also Ctrl+N is optional on the web) that returns to the start screen,
  plus a text of the active mode, e.g. "4 in a row, 15 x 15" (document title too).
- No confirmation on closing/leaving (the desktop confirmation was removed).
- Keyboard cursor: `GridCursor` is built from the model's grid (centre start), so rebuild it for every new model.

## 4. Tests to add (Bun test)
Port `core/tests/smoke.cxx`:
- line counts above; `WinLines` throws for win length 6; `validate` presets and the three error cases
  (`{3,3,4}` BoardTooSmall, `{10,10,2}` WinLengthOutOfRange, `{51,10,5}` BoardTooLarge); `new GameModel` throws on invalid rules.
- `rules(setup)` validates for every mode over sizes `[-5, 0, 3, 4, 5, 10, 50, 51, 1000]` (both sides) and has `winLength === winLengthOf(mode)`;
  `withMode` resets the size and keeps `humanStarts`.
- Random games: a random "human" against the AI to the end, alternating `setHumanStarts`, 20 games in each of
  3x3/3, 15x15/4, 4x4/4, 30x8/4, 35x25/5, 5x5/5 with a seeded RNG: no fault, every game ends.
- 3x3 sanity: the AI takes an immediate win and blocks an immediate loss. (It is greedy one-ply, not a perfect
  3x3 player; minimax is deliberately out of scope.)
- Parity test from `WEB_PORT.md` section 7 per mode if you have desktop reference moves.

## 5. Easy to get wrong
- Forgetting that the threat histogram is length 6 in **all** modes but `isBetter` must start at the real win length.
- Letting `rules()` return an invalid size when the field is blank: clamp, never throw in UI code.
- Re-using a finished `GameModel` for a new mode: build a new one.
- Leaving the 3 x 3 board with tiny `35 x 25` sizing, or the 50 x 50 board unscrollable on small screens
  (allow the board container to scroll or enforce a minimum cell size of about 12 px).
