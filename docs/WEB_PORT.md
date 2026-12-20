# Web port guide: Bun + TypeScript + SolidJS (CSS grid)

This document describes the desktop Tic-Tac-Toe so it can be rebuilt as a web app in a separate repo. It is a spec of **behavior and architecture**, not a line-by-line translation. Source of truth: `core/src/` (logic) and `qt6/src/boardpainter.cxx` (the look: colours, mark proportions, ring rules). The browser does the layout, so the desktop pixel geometry is *not* ported; see section 4.

## 1. Product summary

- Gomoku-style: **5 in a row** wins (horizontal, vertical, both diagonals). Board is **35 × 25** cells by default (`qt6/src/boardwidget.cxx`).
- Human plays **Naught (O)**, AI plays **Cross (X)**. "I start" toggle: if off, the AI opens. The toggle only restarts the game if the board is still empty.
- Outcomes: `HumanWon`, `HumanLost`, `Draw` (board full), shown as a dialog. Win → winning rows highlighted.
- Input: mouse click and hover; keyboard cursor (arrows move, Enter/Space place). On desktop the cursor is hidden after a mouse click and the first Enter/Space only reveals it. The web uses native focus for this (section 6.2).
- Toolbar: New game, "I start" toggle, About. Light and dark themes.

## 2. Architecture to carry over

The central rule: **the core is pure TypeScript with zero DOM/Solid imports**, and the UI holds no copy of the game. Frontends read `model.board` and render it.

```
src/
  core/                    # pure TS, no solid/dom imports, unit-testable with `bun test`
    grid.ts                # Position, Mark, Cell, Move, Grid
    winlines.ts            # WinLines (built once, immutable, shared)
    board.ts               # Board: rules authority
    errors.ts              # error unions + describe()
    turnresult.ts          # TurnResult, GameOutcome
    gamemodel.ts           # GameModel: only code that moves info Board <-> Ai
    gridcursor.ts          # GridCursor: keyboard cursor position only (section 3.8)
    ai/
      ai.ts                # Ai interface
      heuristicai.ts       # HeuristicAi
  ui/
    theme.css              # colour tokens (section 5)
    game.ts                # bridge: GameModel -> per-cell signals (section 2.1)
    Board.tsx              # the CSS grid, keyboard handling
    Cell.tsx               # one <button> + inline SVG mark
    Toolbar.tsx, GameOverDialog.tsx, ErrorDialog.tsx
    App.tsx
  index.tsx
```

Layers and what each knows:

| Layer | Knows about | Must not know about |
|---|---|---|
| `Grid`, `WinLines` | dimensions | board state, AI, UI |
| `Board` | grid, win lines, rules | AI, UI |
| `Ai` | its own representation, win lines | `Board`, UI |
| `GameModel` | Board + Ai | UI |
| `GridCursor` | grid | game state, DOM |
| `ui/*` | read-only board, `GridCursor`, signals | mutating the board directly |

Information flows only as `Move` events, with `GameModel` as the sole bridge between `Board` and `Ai`.

### 2.1 Bridging the mutable model to Solid

`GameModel` stays a mutable class (like the C++), outside any reactive store. Solid is told *which cells to re-read* through fine-grained signals, so a turn updates only the DOM nodes that changed. `ui/game.ts` is the one place that knows both worlds:

```ts
export function createGame(width = 35, height = 25) {
  const model = new GameModel(width, height);
  const board = model.board;                       // ReadonlyBoard
  const cursor = new GridCursor(board.grid);

  // One "dirty" signal per cell. It carries no data: the cell re-reads the board.
  const dirty = Array.from({ length: board.grid.cellCount },
    () => createSignal<void>(undefined, { equals: false }));
  const touch = (i: number) => dirty[i]![1]();     // fire

  // Plain (non-reactive) values; a cell reads them *after* tracking its dirty signal,
  // and sync() touches the old and the new index whenever one changes.
  let lastIndex: number | undefined;
  const [outcome, setOutcome] = createSignal<GameOutcome>("none");
  const [error, setError] = createSignal<GameError | undefined>();

  // Cell.tsx reads this, so it re-runs only when *its* cell fired:
  const cellAt = (i: number) => { dirty[i]![0](); return board.cellAt(i); };
  const isWinning = (i: number) => { dirty[i]![0](); return board.isWinningCell(i); };

  const isLast = (i: number) => { dirty[i]![0](); return lastIndex === i; };
  const isCursor = (i: number) => { dirty[i]![0](); return cursor.index === i; };
  ...
}
```

Solid 2 has **no `createSelector` and no `batch()`** (verified against solid-js 2.0.6). Updates are batched automatically and flushed on the microtask queue; call `flush()` if you need the DOM updated synchronously. The "touch the old and the new cell" pattern above replaces the selector and is equally O(1).

After every `GameModel` call, `sync(result)` does the following:
- for each move in `TurnResult` (`human`, `ai`): `touch(index)`;
- touch the previous `lastIndex` and the new one, then store the new one (same for the keyboard cursor index when it moves);
- on `humanWon` / `humanLost`: `touch` every `board.winningCells()` index;
- on `newGame()`: touch **all** cells once (the only O(cells) operation), clear last/outcome;
- `setOutcome(result.outcome)`; on a non-rejected error `setError(...)`.

This keeps the desktop rule "the UI keeps no copy of the game": signals only say *something changed*, and the cell values come from `board.cellAt(i)`.

### Web-specific decisions

- **Layout and hit-testing belong to the browser**: a CSS grid of `<button>` cells (section 4). There is no pixel geometry class, no canvas and no `devicePixelRatio` handling.
- **Hover** is CSS `:hover`; **keyboard focus** is native focus (`:focus-visible`). No JavaScript runs for hover.
- **AI on the main thread** is fine (one-ply scoring, a few ms). If a bigger AI is added later, put it in a Web Worker behind the same `Ai` interface and make `play` return a `Promise`.
- **Result type instead of `std::expected`**: `type Result<T, E> = { ok: true; value: T } | { ok: false; error: E }`. Do not throw for expected failures; throw only for broken invariants (e.g. a 0×0 grid).
- **Indexing**: row-major `index = y * width + x`. Use `Uint8Array` for cells (0 empty, 1 cross, 2 naught) and for the AI's per-line counters.
- **Solid idioms**: components run once, so never destructure props; read signals inside JSX or `createMemo`; use `<For>` for lists (here the cells are a fixed-length list, so create them once with `<Index each={cells}>` or a plain array of indexes).
- **i18n**: Qt has Hungarian (`qt6/translations/tictactoe_hu.ts`). Optional for the web; keep all UI strings in one dictionary so it can be added later.

## 3. Core specification

### 3.1 grid.ts

```ts
export interface Position { x: number; y: number }
export type Mark = "cross" | "naught";
export type Cell = "empty" | "cross" | "naught";   // or numeric enum for speed
export interface Move { position: Position; mark: Mark }
export const opposite = (m: Mark): Mark => (m === "cross" ? "naught" : "cross");

export class Grid {
  constructor(readonly width: number, readonly height: number) { /* throw if < 1 */ }
  get cellCount() { return this.width * this.height }
  contains(p: Position): boolean
  index(p: Position): number | undefined      // undefined when out of bounds
  position(index: number): Position           // x = i % w, y = floor(i / w)
}
```

### 3.2 winlines.ts

`WIN_LENGTH = 5`. `WinLines(grid)` enumerates **every possible winning row**: for every cell and each direction in `[(1,0), (0,1), (1,1), (-1,1)]`, if the cell `start + 4*dir` is inside the grid, record the 5 cell indexes as a line. Also build `through[cellIndex]: number[]`, the ids of all lines containing that cell. Build once per grid; share it between Board and Ai (immutable).

### 3.3 board.ts: rules authority

State: `cells`, `history: Move[]`, `status: "inProgress" | "won" | "draw"`, `winningCells: Position[]`, `winningMask: boolean[]`.

`place(move): Result<MoveResult, MoveError>`, checked in this order:
1. status is not in-progress → `GameOver`
2. history non-empty and `history.at(-1).mark === move.mark` → `NotYourTurn` (the first move may be either mark; after that marks alternate)
3. out of bounds → `OutOfBounds`
4. cell not empty → `CellOccupied`

Then set the cell and push to history. **Win check looks only at lines through the new cell**: if every cell of such a line holds the placed mark, it wins. Collect all cells of all winning lines (a move can complete several), sort and deduplicate them, set `winningMask`, status `won`. Otherwise if `history.length === cellCount` → `draw`.

Also: `cell(p)`, `cellAt(i)`, `lastMove()`, `winner()`, `isWinningCell(i)`, `reset()`.

`MoveError = "OutOfBounds" | "GameOver" | "NotYourTurn" | "CellOccupied"`.

### 3.4 ai/ai.ts

```ts
export interface Ai {
  newGame(lines: WinLines, mySide: Mark): void;            // discards all state
  // opponent === undefined only when the AI opens. The AI applies its own answer to
  // itself before returning, so the caller MUST place exactly that move.
  play(opponent: Position | undefined): Result<Position, AiError>;
}
type AiError = "NotStarted" | "InvalidOpponentMove" | "NoMovesLeft";
```

The AI keeps **its own representation** and is never handed the `Board`.

### 3.5 ai/heuristicai.ts: the algorithm (port exactly)

Greedy one-ply AI. State: `occupied[]`, `mineInLine[lineId]`, `theirsInLine[lineId]` (counts), `freeCells`.

`play(opponent)`:
1. Not started → `NotStarted`.
2. If `opponent` given: out of bounds or occupied → `InvalidOpponentMove`; else mark occupied and increment `theirsInLine` for every line through it.
3. `freeCells === 0` → `NoMovesLeft`.
4. For every empty cell compute `scoreOf(cell)` and keep the best. Iterate column-major (outer `x`, inner `y`). Among cells with equal best score pick one **uniformly at random** via reservoir sampling: on a strictly better score reset `ties = 1`; on an equal score `ties++` and replace `best` when `randomInt(0, ties-1) == 0`. The RNG is injectable (`rng: () => number`, default `Math.random`) so tests can pin it.
5. Apply the chosen cell as mine, return its position.

A `ThreatHistogram` is an array of length `WIN_LENGTH + 1` (6). For a profile: `mine[k]` = number of rows that only I can still complete (opponent has 0 marks) holding ≥ k of my marks (`mine[0]` = all such open rows). `theirs[k]` is the same for the opponent.

`addLine(profile, mine, theirs, sign)`:
```
if theirs == 0: profile.mine[0] += sign;   for k in 1..mine:   profile.mine[k]   += sign
if mine   == 0: profile.theirs[0] += sign; for k in 1..theirs: profile.theirs[k] += sign
```

`scoreOf(cell)` returns the **change** of the whole board's profile if I placed there: start from zero; for each line through the cell with counts `(m, t)`: `addLine(change, m, t, -1)` then `addLine(change, m + 1, t, +1)`. Only the lines through the candidate are visited, which is the whole performance trick.

`isBetter(a, b)`, lexicographic from the longest rows down:
```
for k = WIN_LENGTH down to 0:
  if a.theirs[k] != b.theirs[k]: return a.theirs[k] < b.theirs[k]   // fewer opponent threats is better
  if a.mine[k]   != b.mine[k]:   return a.mine[k]   > b.mine[k]     // more of my threats is better
return false
```

Because the C++ and TS versions should behave identically, **write a parity test**: replay a fixed move sequence and compare the AI's answers with the desktop build (see section 7).

### 3.6 errors.ts, turnresult.ts

```ts
type GameOutcome = "none" | "humanWon" | "humanLost" | "draw";
interface TurnResult { human?: Move; ai?: Move; outcome: GameOutcome }

type GameErrorKind = "OutOfBounds" | "GameOver" | "NotYourTurn" | "CellOccupied"   // human move rejected, nothing changed
                   | "AiFailed" | "AiInvalidMove";                                   // faults
interface GameError {
  kind: GameErrorKind; position?: Position;
  moveCause?: MoveError;   // AiInvalidMove: why the board rejected the AI's move
  aiCause?: AiError;       // AiFailed
  moveNumber: number;      // history length when it happened
}
isRejectedHumanMove(e) = e.kind is not AiFailed / AiInvalidMove
```

`describe(e)` produces e.g. `AI proposed an invalid move (CellOccupied) at (7,3) after 14 moves`. Messages: "Move outside of the table", "The game is over", "Not your turn", "The cell is occupied", "The AI failed (cause)", "The AI proposed an invalid move (cause)", then ` at (x,y)` if there is a position, then ` after N moves`.

### 3.7 gamemodel.ts: the single entry point

Owns `WinLines`, `Board`, `Ai` (default `HeuristicAi`, injectable), `humanMark = "naught"`, `humanStarts = true`, and `fault?: GameError`. Constructor: `new GameModel(35, 25, ai?)`, then `ai.newGame(lines, opposite(humanMark))`.

- `placeHuman(p): Result<TurnResult, GameError>`
  1. If faulted → return the stored fault.
  2. `board.place({p, humanMark})`; on error return `{kind: <mapped>, position: p, moveNumber: history.length}` (state unchanged).
  3. If the move won → outcome `humanWon`, **the AI does not answer**. If the board is full → `draw`.
  4. Otherwise `answer(turn, p)`.
- `answer(turn, humanMove?)`: `ai.play(humanMove)`; on error, **fault** with `AiFailed`. Place the AI move on the board; on error, **fault** with `AiInvalidMove` (the AI and board have diverged for good). Fill `turn.ai`, and set the outcome from the status (`won` → `humanLost`, `draw` → `draw`).
- `fault(err)`: stamp `moveNumber`, store it, return it. Every later operation returns the same error until `newGame()`.
- `newGame()`: clear fault, `board.reset()`, `ai.newGame(...)`; if the human does not start, `answer(emptyTurn, undefined)` so the AI opens.
- `setHumanStarts(b)`: store it; only if the board is empty, call `newGame()`; otherwise return an empty turn.
- `board` getter exposes the **read-only** board (`ReadonlyBoard` interface type, without `place`/`reset`).

### 3.8 gridcursor.ts

The desktop `GridGeometry` (cell size, offsets, `cellRect`, `hitTest`, mouse hover) is **not ported**: the browser's layout and event targets replace it. What remains is the keyboard cursor, which is still pure and testable:

- Starts at the centre: `{ x: floor(w/2), y: floor(h/2) }`.
- `move(dx, dy)`: clamps to the grid (no wrap).
- `position`, `index` (row-major) getters, and `set(position)` so a mouse click or a focus event can sync it.

## 4. Rendering spec (CSS grid)

The desktop painter draws everything by hand; here the same look is expressed as CSS plus one tiny component. Keep the values (they come from `qt6/src/boardpainter.cxx`).

### 4.1 Board

```tsx
<div class="board" role="grid" aria-label="Tic-Tac-Toe board"
     style={{ "--cols": width, "--rows": height }}
     onClick={onClick} onKeyDown={onKeyDown}>
  <Index each={indexes}>{(i) => <Cell index={i()} />}</Index>
</div>
```

```css
.board {
  display: grid;
  grid-template-columns: repeat(var(--cols), 1fr);
  grid-template-rows: repeat(var(--rows), 1fr);
  aspect-ratio: var(--cols) / var(--rows);          /* square cells */
  width: min(100%, calc((100dvh - var(--toolbar-h)) * var(--cols) / var(--rows)));
  margin: auto;                                      /* centred, like the desktop board */
  gap: 1px; padding: 1px;
  background: var(--grid);                           /* the gap shows through as grid lines */
}
```

- Grid lines are the 1px gap over the `--grid` background, so there is no per-line drawing. On fractional sizes a line can look softer than the desktop's snapped lines; accept it, or round the board width down to a multiple of `--cols` in a `ResizeObserver` if it bothers you.
- Size limits (desktop): preferred ≈ 25 px per cell (875×625), minimum ≈ 10 px per cell. Use `min-width: calc(var(--cols) * 10px)` and let the page scroll below that.
- Use **one delegated click handler** on the board that reads `data-index` from the `<button>` (`event.target.closest("[data-index]")`) instead of 875 handlers.

### 4.2 Cell

A `<button type="button" data-index={i}>` with `aria-label` ("column 7, row 3, empty / cross / naught"), `tabindex={isCursor(i) ? 0 : -1}` (roving tabindex), and `aria-disabled` (not `disabled`, which would drop focus) for occupied cells or after game over. CSS classes derive from signals:

| Condition | Style |
|---|---|
| default | `background: var(--cell)` |
| `:hover` (and not occupied / game over) or `:focus-visible` | `background: var(--hover-fill)` |
| `isWinning(i)` | `background: var(--win)` (takes precedence over hover fill) |
| hover or focus ring | `box-shadow: inset 0 0 0 2px var(--hover-ring)` |
| `isLast(i)` | `box-shadow: inset 0 0 0 2px var(--last)` |
| `isLast(i)` **and** hover/focus | last ring moves **inward by one ring width**: `box-shadow: inset 0 0 0 2px var(--hover-ring), inset 0 0 0 4px var(--last)` |

(The ring is 2px, drawn inside the cell, square corners, as on desktop.)

Marks are inline SVG, `viewBox="0 0 100 100"`, size 100% of the cell. `MarkerInset = 12`, `MarkerStroke = 9` (0.12 and 0.09 of the cell):

```tsx
// naught: circle inside the inset rect, stroke is centred on the edge, so the radius is
// (100 - 2*12)/2 - 9/2 = 33.5
<circle cx="50" cy="50" r="33.5" fill="none" stroke="var(--naught)" stroke-width="9" />
// cross: two diagonals between the inset corners, round caps
<path d="M12 12 L88 88 M12 88 L88 12" stroke="var(--cross)" stroke-width="9" stroke-linecap="round" fill="none" />
```

Render the SVG only when `cellAt(i)` is not `empty` (`<Show>`). Do not animate the board's geometry; a short opacity or scale-in on the new mark is fine if it respects `prefers-reduced-motion`.

## 5. Design tokens

Same palette as the desktop app (Win32 `theme::` in `win32/src/D2BrushToolkit.hpp` = Qt light theme; Qt also has a dark variant). Note that in both themes **X is green and O is orange**.

| Token | Light | Dark | Used for |
|---|---|---|---|
| `background` | `#F4F6F9` | `#1E1F22` | window / area around the board |
| `cellFill` | `#FFFFFF` | `#2B2D30` | empty cell |
| `gridLine` | `#D9DFE7` | `#3C3F44` | grid lines |
| `cross` | `#15803D` | `#4ADE80` | X (the AI) |
| `naught` | `#EA580C` | `#FB923C` | O (the human) |
| `winFill` | `#FEF3C7` | `#4A3B12` | winning cells |
| `lastMove` | `#F59E0B` | `#F59E0B` | ring around the last move |
| `hoverRing` | `#5FBF8F` | `#3F9F73` | hover ring and keyboard cursor |
| `hoverFill` | `#EEF9F3` | `#2F3B35` | hovered / cursor cell fill |

Implement as CSS custom properties, one source for the board and the chrome:

```css
:root {
  --bg: #F4F6F9; --cell: #FFFFFF; --grid: #D9DFE7;
  --cross: #15803D; --naught: #EA580C;
  --win: #FEF3C7; --last: #F59E0B; --hover-ring: #5FBF8F; --hover-fill: #EEF9F3;
}
@media (prefers-color-scheme: dark) {
  :root {
    --bg: #1E1F22; --cell: #2B2D30; --grid: #3C3F44;
    --cross: #4ADE80; --naught: #FB923C;
    --win: #4A3B12; --last: #F59E0B; --hover-ring: #3F9F73; --hover-fill: #2F3B35;
  }
}
```

Because the board is plain DOM, the tokens apply directly and dark mode follows `prefers-color-scheme` with no JavaScript. If you add a manual theme toggle later, put the dark values under `:root[data-theme="dark"]` too.

Chrome (toolbar, dialogs): flat, light, neutral. Use `--bg` for surfaces, `--grid` for borders and dividers, and `--cross` (green) as the accent for primary buttons and focus rings. Use a system font stack.

## 6. UI behavior

### 6.1 Flow

- Click (delegated): read `data-index`, convert with `grid.position(i)`, call `game.place(position)` which runs `model.placeHuman`, then `sync(result)`.
- Rejected human moves (`isRejectedHumanMove`): ignore silently. Other errors: show a blocking "Internal error: start a new game" dialog with `describe(error)`.
- On success the outcome dialog shows "You won!", "You lost!" or "The board is full: it's a draw." (title "Game over"); `none` shows nothing. Use `<dialog>` + `showModal()`.
- Show the dialog **after** the DOM has updated (Solid 2 batches updates and flushes them in a microtask, so call `flush()` or open it in `requestAnimationFrame`), so the final position and the highlighted win are visible behind it.
- New game: `model.newGame()`, then `sync` (the AI may have opened). "I start" toggle: `model.setHumanStarts(b)`; the model restarts only if the board is empty.
- After game over, cells are `aria-disabled`; clicks are ignored (the board would reject them with `GameOver` anyway, which is also silently ignored).

### 6.2 Keyboard (deviation from desktop)

Desktop keeps a custom cursor that mouse clicks hide, and the first Enter/Space only reveals it. On the web, **native focus is the cursor**:

- Roving tabindex: only the cell at `GridCursor.index` has `tabindex=0`, so Tab enters the board at the cursor (initially the centre) and leaves it on the next Tab.
- Arrow keys on the board: `preventDefault()` (no page scroll), `cursor.move(dx, dy)`, then focus the new cell's button (`board.querySelector('[data-index="…"]').focus()`).
- Enter / Space: the browser's native button activation places the mark. This is the one intended difference: tabbing in already shows the ring (`:focus-visible`), so there is no "first press only reveals" step.
- Mouse clicks do not show a focus ring (`:focus-visible` is false for pointer focus), which reproduces "cursor hidden after a click". Sync the cursor on click with `cursor.set(position)` so arrow keys continue from the clicked cell.
- Do not focus the board on mount automatically; do move focus into it after "New game" only if the user used the keyboard.

## 7. Setup and testing

```
bun init
bun add solid-js @solidjs/web @solidjs/compiler     # pin exact versions (2.0.x)
```

**Bun alone works with Solid 2**, with one ~15-line plugin of your own. Solid 2 ships a native Oxc compiler (`@solidjs/compiler`, prebuilt binaries for win/linux/mac, wasm fallback) with a `transform()` / `transformAsync()` API and **no Babel dependency**. Tested with Bun 1.4.4 + solid-js 2.0.6 + @solidjs/compiler 2.0.5: `Bun.build` bundles and minifies a small Solid app in about 25 ms. The old `@dschz/bun-plugin-solid` and `bun-plugin-solid` hard-depend on `babel-preset-solid`, which no longer exists in 2.x: do not use them.

```ts
// solid-plugin.ts
import { transformAsync } from "@solidjs/compiler";
import type { BunPlugin } from "bun";

export const solid = (): BunPlugin => ({
  name: "solid",
  setup(build) {
    build.onLoad({ filter: /\.[jt]sx$/ }, async ({ path }) => {
      const src = await Bun.file(path).text();
      const { code } = await transformAsync(src, { filename: path, generate: "dom" });
      return { contents: code, loader: path.endsWith("tsx") ? "ts" : "js" };   // Bun strips the TS
    });
  },
});
```

- **Build**: `Bun.build({ entrypoints: ["./src/index.tsx"], target: "browser", minify: true, conditions: ["browser"], define: { "process.env.NODE_ENV": '"production"' }, plugins: [solid()] })`. Without the `NODE_ENV` define Bun picks Solid's dev build (about 135 KB instead of about 41 KB for the test app).
- **Dev server**: register the plugin in `bunfig.toml` (`[serve.static] plugins = ["./solid-plugin.ts"]`) and run `bun ./index.html`. The server started in my test; I did **not** verify rendering in a browser or HMR. Solid's refresh transform (`transformRefresh`) only supports `bundler: "vite"` or `"standard"`, so expect a full reload on edits with Bun, not component-level HMR. For this small app that is fine.
- **Not verified**: a real browser run of the app, the dev server path (only the production `Bun.build` path was exercised), and the right `jsxImportSource` for editor typing (probably `@solidjs/web`; the compiler itself does not need it). Fall back to Vite + `@solidjs/vite-plugin` (renamed from `vite-plugin-solid`) if the dev server misbehaves; the core and UI code do not change.
- Solid 2 API changes met while testing: `classList` is removed (use `class={{ on: cond }}` or an array), `createSelector` and `batch` are gone, `render` comes from `@solidjs/web`. Check every Solid snippet in this doc against the 2.0 docs before copying; the sample code was written from the 1.x API in places.

- `tsconfig`: `"strict": true`, `"noUncheckedIndexedAccess": true`, `"jsx": "preserve"`, `"jsxImportSource": "@solidjs/web"` (check). Give `src/core` its own `tsconfig.core.json` with `"lib": ["ESNext"]` (no DOM) so accidental DOM use is a compile error.
- The desktop project has **no tests**; add them in the port, since the core is pure: `bun test`.
  - `winlines`: for 5×5 there are 5 + 5 + 1 + 1 = 12 lines; for 35×25 count them by formula as a sanity check.
  - `board`: alternation, occupied, out of bounds, game over, win in each of the 4 directions, a double-line win (cross shape) highlights all cells, draw on a full board.
  - `gamemodel`: the AI does not answer a winning human move; the AI opens when `humanStarts=false`; a faulty fake `Ai` (injected) faults the model until `newGame()`.
  - `heuristicai` parity: replay a fixed human move list on the desktop build and the TS build, and assert the same AI replies. A cheap way: log the moves from a small C++ driver linked against `TicTacToeCore` and paste them in as fixtures.
  - `gridcursor`: starts at the centre, `move` clamps at all four edges.
- UI: optional `@solidjs/testing-library` smoke test (click a cell, expect one `svg` in it and the AI's reply in another cell). Check by hand that only the changed cells update (browser devtools "paint flashing").

## 8. Suggested porting order

1. `core/` in order: `grid` → `winlines` → `board` → `errors/turnresult` → `ai` → `gamemodel` → `gridcursor`, with tests, before touching Solid.
2. `theme.css` + a static `Board`/`Cell` rendered from a hand-built `Board` (check colours, marks, rings, light and dark).
3. `ui/game.ts` (the signal bridge), click handling, outcome and error dialogs.
4. Keyboard (roving tabindex, arrows), toolbar (New game, "I start", About).
5. Responsive sizing, paint-flashing check, then optional i18n and a Web Worker AI.

## 9. Things easy to get wrong

- The AI tie-break is random (reservoir sampling over equal-best cells), so replies are not reproducible unless the RNG is injected. Parity tests must pin the RNG or compare scores, not cells.
- The AI must receive the human move only through `play(opponent)`; it is not allowed to look at the `Board`.
- A human winning move ends the turn with no AI reply; the AI answer is skipped for draws too.
- The board's first move may be either mark; this is what lets the AI open in "I don't start" mode.
- The last-move ring shifts inward when it overlaps the hover or focus ring.
- Keep `GameModel` mutable and outside Solid stores. Wrapping the board in `createStore` would proxy 875 cells and the history for no gain; use the per-cell dirty signals.
- Solid: don't destructure props, and don't read signals outside tracking scopes (a `const m = cellAt(i)` at the top of a component runs once and never updates).
- Don't give each cell its own event handler or inline closures that capture changing state; delegate on the board.
- Avoid the `disabled` attribute on cells: it removes them from keyboard focus and breaks the roving tabindex. Use `aria-disabled`.
