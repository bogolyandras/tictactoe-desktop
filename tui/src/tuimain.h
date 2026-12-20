#ifndef TUIMAIN_H
#define TUIMAIN_H

#include <string>
#include <vector>

#include "screen.h"
#include "terminal.h"
#include "theme.h"

// Runs the game on the given terminal until the player quits or the terminal closes. Switches the
// terminal into app mode and always switches it back. Returns the process exit code.
struct Appearance {
	Theme theme = Theme::dark();
	ColorDepth depth = ColorDepth::TrueColor;
};
int runApp(Terminal& terminal, const Appearance& appearance = {});

// The program: parses the arguments (UTF-8, args[0] is the program name), opens the real terminal
// and runs the game on it. Called by the platform's entry point.
int run(const std::vector<std::string>& args);

#endif // TUIMAIN_H
