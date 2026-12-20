#include "tuimain.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string_view>

#include "screen.h"
#include "tuiapp.h"
#include "vt.h"

namespace {

void printUsage(std::FILE* out)
{
	std::fputs(
		"Usage: tictactoe-tui [--theme auto|dark|light] [--colors truecolor|256] [--help]\n"
		"\n"
		"Tic-Tac-Toe in the terminal. Pick the rules in the menu, then get your marks in a row\n"
		"against the computer.\n"
		"\n"
		"  Menu:  Up/Down select, Left/Right change (Shift: by 5), Enter start, q quit\n"
		"  Game:  arrows or mouse move, Enter or click place, n new game, m menu, q quit\n"
		"\n"
		"  --theme   dark or light palette; auto looks at COLORFGBG and then the Windows app theme, else dark.\n"
		"            The colors are fixed, they do not depend on the terminal's own theme.\n"
		"  --colors  truecolor (default) or 256 for terminals without 24-bit color.\n",
		out);
}

}   // namespace

int runApp(Terminal& terminal, const Appearance& appearance)
{
	using namespace std::chrono_literals;

	TuiApp app(terminal.size(), appearance.theme);
	Screen screen;
	Presenter presenter(appearance.depth);

	terminal.write(vt::enterApp);
	struct Restore {
		Terminal& terminal;
		~Restore() { terminal.write(vt::leaveApp); }
	} restore{ terminal };

	const auto handle = [&](const Event& event) {
		if (std::holds_alternative<ResizeEvent>(event)) {
			presenter.invalidate();   // what the terminal shows after a resize is not what we drew
		}
		app.handle(event);
	};
	const auto render = [&] {
		app.draw(screen);
		if (const std::string frame = presenter.present(screen); !frame.empty()) {
			terminal.write(frame);
		}
	};

	render();
	while (!app.finished()) {
		const std::optional<Event> event = terminal.poll(24h);
		if (!event) {
			continue;
		}
		handle(*event);
		// A burst of mouse moves is handled in one go, then drawn once.
		while (!app.finished()) {
			const std::optional<Event> more = terminal.poll(0ms);
			if (!more) {
				break;
			}
			handle(*more);
		}
		render();
	}
	return 0;
}

int run(const std::vector<std::string>& args)
{
	ThemeChoice themeChoice = ThemeChoice::Auto;
	std::optional<ColorDepth> depthChoice;
	const auto fail = [&](const std::string& message) {
		std::fprintf(stderr, "tictactoe-tui: %s\n\n", message.c_str());
		printUsage(stderr);
		return 2;
	};
	for (size_t i = 1; i < args.size(); i++) {
		const std::string& arg = args[i];
		if (arg == "-h" || arg == "--help") {
			printUsage(stdout);
			return 0;
		}
		if (arg == "--theme" || arg == "--colors") {
			if (i + 1 >= args.size()) {
				return fail(arg + " needs a value");
			}
			const std::string& value = args[++i];
			if (arg == "--theme" && value == "auto") {
				themeChoice = ThemeChoice::Auto;
			}
			else if (arg == "--theme" && value == "dark") {
				themeChoice = ThemeChoice::Dark;
			}
			else if (arg == "--theme" && value == "light") {
				themeChoice = ThemeChoice::Light;
			}
			else if (arg == "--colors" && value == "truecolor") {
				depthChoice = ColorDepth::TrueColor;
			}
			else if (arg == "--colors" && value == "256") {
				depthChoice = ColorDepth::Palette256;
			}
			else {
				return fail("unknown value '" + value + "' for " + arg);
			}
			continue;
		}
		return fail("unknown argument '" + arg + "'");
	}

	const char* colorFgBg = std::getenv("COLORFGBG");
	const char* termProgram = std::getenv("TERM_PROGRAM");
	Appearance appearance;
	appearance.theme = themeFor(themeChoice, colorFgBg ? colorFgBg : "");
	if (themeChoice == ThemeChoice::Auto && (!colorFgBg || !*colorFgBg)) {
		// The terminal did not say; the system's app theme is the next best hint.
		if (const std::optional<bool> light = systemPrefersLight()) {
			appearance.theme = *light ? Theme::light() : Theme::dark();
		}
	}
	// Terminal.app is the one common terminal without true color.
	const bool noTrueColor = termProgram && std::string_view(termProgram) == "Apple_Terminal";
	appearance.depth = depthChoice.value_or(noTrueColor ? ColorDepth::Palette256 : ColorDepth::TrueColor);

	auto terminal = makeTerminal();
	if (!terminal) {
		std::fprintf(stderr, "tictactoe-tui: %s\n", terminal.error().c_str());
		return 1;
	}
	return runApp(**terminal, appearance);
}
