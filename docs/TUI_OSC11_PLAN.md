# TUI: detect the terminal's background with OSC 11

Status: not started. Optional: `--theme dark|light` already works, this only makes `--theme auto` smarter.

## Goal

Choose the dark or light palette (`Theme::dark()` / `Theme::light()`, `tui/src/theme.h`) from the
terminal's real background colour instead of guessing.

Today `--theme auto` (`themeFor()` in `tui/src/theme.cxx`, called from `run()` in
`tui/src/tuimain.cxx`) uses, in order:

1. `COLORFGBG` (set only by rxvt, Konsole and a few others),
2. `systemPrefersLight()`, the Windows app theme (`terminal_win32.cxx`; always empty on POSIX),
3. dark.

Both hints can be wrong or missing. The app paints its own background, so a wrong guess is
readable, just not matching.

## The protocol

- Query: `ESC ] 11 ; ? ESC \` (the terminator may also be BEL, `0x07`). Write it to the terminal.
- Reply, on stdin: `ESC ] 11 ; rgb:RRRR/GGGG/BBBB` followed by BEL or `ESC \`.
  - Each channel is 1 to 4 hex digits; scale by its own width (`ff` and `ffff` are both full).
  - Some terminals send `#rrggbb` or `rgba:` instead; accept `rgb:` and `#rrggbb`, ignore the rest.
- Light or dark: luminance `0.299 r + 0.587 g + 0.114 b` on 0..1, light if above 0.5.
- Terminals that do not support it send nothing. That is a normal outcome, so a timeout is
  required.

Support (as far as known, check before relying on it): xterm, kitty, iTerm2, Konsole, VTE
(GNOME Terminal), WezTerm, foot, recent Windows Terminal. Not: classic conhost, macOS
Terminal.app, the Linux virtual console. Over SSH and in tmux it works if the outer terminal
supports it and the multiplexer passes it through (tmux needs `allow-passthrough` or answers
itself).

## Design

1. **Parser** (`tui/src/inputparser.cxx`). It currently skips unknown sequences. Add OSC
   handling: after `ESC ]`, read up to BEL or `ESC \`, cap the length (about 64 bytes) so garbage
   cannot swallow input forever. If it starts with `11;`, parse the colour and emit an event.
   Everything else is skipped as now.
2. **Event** (`tui/src/terminal.h`). Add `struct BackgroundEvent { int r, g, b; }` (0..255) and
   add it to the `Event` variant. `TuiApp::handle` ignores it (it falls into the `ClosedEvent`
   `else` today: **fix that branch to check `ClosedEvent` explicitly**, or the app will quit).
3. **Query at startup** (`tuimain.cxx`, in `run()` before `runApp`, only when the theme choice is
   Auto and stdout is a terminal):
   - `terminal.write("\x1b]11;?\x1b\\")`, then `poll(100ms)` in a loop until a `BackgroundEvent`
     arrives or about 100 ms have passed in total.
   - Other events seen while waiting (keys typed early, a resize) must not be lost: collect them
     and hand them to the app afterwards, or only wait while nothing else arrives. Simplest is to
     let `runApp` take an optional list of initial events.
   - Do it before `vt::enterApp`, or after; the alternate screen does not matter for OSC 11.
4. **Order** in `themeFor` / `run()`: OSC 11, then `COLORFGBG`, then `systemPrefersLight()`, then
   dark. Add a pure function, for example `ThemeChoice themeFromBackground(int r, int g, int b)`
   in `theme.cxx`, so it is testable.
5. **Windows**: `ENABLE_VIRTUAL_TERMINAL_INPUT` is already on, so a reply arrives as bytes in the
   same stream. conhost will not reply, so the timeout is the normal path there.
6. **Cost**: a terminal that never replies adds the timeout to every start. Keep it short, and
   consider skipping the query when `TERM=dumb` or `TERM=linux`.

## Tests (`tui/tests/tuitest.cxx`, `FakeTerminal`)

- Parser: replies with BEL and with `ESC \`, 1/2/4-digit channels, `#rrggbb`, split across
  `feed` calls, a reply embedded between key presses, an over-long or unterminated OSC, an OSC
  other than 11. None of them may break the key and mouse parsing around them.
- `themeFromBackground`: black, white, mid grey just below and above the threshold, a saturated
  colour.
- Startup: a scripted reply picks the matching theme; no reply (script of only `ClosedEvent`)
  falls back to the old order; keys typed while waiting still reach the app.
- Confirm the check that `TuiApp` no longer treats an unknown event as "closed".

## Manual checks

- Windows Terminal with a light and a dark scheme, `--theme auto` each time.
- A Linux terminal that supports it (kitty, VTE) and one that does not, plus the Linux console.
- Over SSH, and inside tmux.
- WSL under Windows Terminal (`/mnt/c` exe is not involved; run the Linux build).

## Update when done

- `--help` text in `printUsage()` (`tuimain.cxx`): the `--theme auto` line.
- The `tui/` bullet in `AGENTS.md`, which describes the auto order.
- Delete this file, as was done for the other finished plans.
