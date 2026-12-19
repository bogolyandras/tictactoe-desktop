# Idea: bigger menu text in the Win32 frontend

Status: not implemented, parked for later.

## Problem

The menu bar and its dropdowns in `win32/` look small. They are a standard `HMENU` loaded from
`IDR_MENU` (`win32/resource/resource.rc`), so Windows draws them with the system menu font
(`lfMenuFont` in `NONCLIENTMETRICS`) at the current DPI. There is no API to change the font or size
of a single standard menu.

## What was already tried

- `win32/resource/app.manifest` now declares Per-Monitor V2 DPI awareness, and the Direct2D render
  target in `D2BrushToolkit.cpp` is pinned to 96 DPI so drawing units equal client pixels (what
  `GridGeometry` uses). This makes the menu follow Windows display scaling, but at 100% scaling it
  changes nothing. It does not make the menu bigger by itself.

## Options

1. **Raise Windows display scaling** (125% or more). No code. Affects everything, and the app now
   handles it.
2. **Per-app override:** exe Properties, Compatibility, "Change high DPI settings", scaling performed
   by System. No code, but the window gets blurry.
3. **Change the system menu font** with `SystemParametersInfo(SPI_SETNONCLIENTMETRICS)`. Rejected:
   it changes every app and persists after exit.
4. **Owner-draw the menu** (the plan below). The only way to get larger menu text at 100% scaling.
5. **Drop the menu bar** for a button or right-click `TrackPopupMenu`, owner-drawn the same way.
   Similar effort, fewer parts to draw.

## Plan for option 4 (about 60-80 lines in `winmain.cxx`)

Keep the existing `HMENU`, accelerators and `WM_COMMAND` handling.

1. At startup, walk the menu (and submenus) and set `MFT_OWNERDRAW` on each item with
   `SetMenuItemInfo`. Keep the item text in `dwItemData` (or a side table), since owner-drawn items
   no longer carry it.
2. `WM_MEASUREITEM`: measure the text with the larger font and return the item size. Reserve room
   for the check mark and for the right-aligned accelerator text (`\tCtrl+N`).
3. `WM_DRAWITEM`: fill the background (normal, selected, disabled), draw the text, handle the `&`
   mnemonic underline, draw the check mark for `ID_OPTIONS_IAMSTARTING`, and draw separators.
4. Font: about 125% of the system menu font (from `SystemParametersInfo(SPI_GETNONCLIENTMETRICS)`),
   so it stays tied to the user's setting. Recreate it on `WM_DPICHANGED` and `WM_SETTINGCHANGE`.

Things to watch: the menu bar height itself is set by the system, so a much larger font may need
the bar items measured with extra padding; the checked state is toggled in `winmain.cxx` around
the `GetMenuItemInfo`/`SetMenuItemInfo` calls (`ID_OPTIONS_IAMSTARTING`), and that code must keep
working with owner-draw items.

## Background

Electron (Chromium) and Qt Widgets draw their own menus, which is why they can restyle them. Win32
`HMENU` is native and gets the system look and accessibility for free, but cannot be resized
without owner-drawing.
