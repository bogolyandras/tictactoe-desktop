#ifndef THEME_H
#define THEME_H

#include <string_view>

#include "screen.h"

// Every color the frontend draws with. The app paints a background in every cell, so the look does
// not depend on the terminal's own palette or its dark/light setting; the theme only decides which
// of the two palettes is used.
struct Theme {
	Color background;
	Color text;
	Color dim;
	Color title;
	Color focusBackground;   // the focused menu row
	Color focusText;
	Color warning;
	Color good;
	Color bad;
	Color boardLight;        // the two squares of the checkerboard
	Color boardDark;
	Color highlight;         // the keyboard cursor and the mouse hover
	Color winBackground;
	Color winMark;
	Color human;             // O
	Color computer;          // X

	[[nodiscard]] static Theme dark();
	[[nodiscard]] static Theme light();
};

enum class ThemeChoice { Auto, Dark, Light };

// What Auto means: the terminal's background as far as the environment tells. COLORFGBG is set by
// rxvt, Konsole, some xterm setups and others to "foreground;background" in ANSI color numbers
// (7 and 15 are light); empty or unreadable means unknown, which is taken as dark.
[[nodiscard]] Theme themeFor(ThemeChoice choice, std::string_view colorFgBg);

#endif // THEME_H
