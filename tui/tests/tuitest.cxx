// Tests of the terminal frontend that need no real terminal: the input parser, the frame
// diffing (checked by replaying its output on a FakeTerminal), and the whole app driven by scripted
// events.
#include <cstdio>
#include <string>
#include <vector>

#include "faketerminal.h"
#include "inputparser.h"
#include "screen.h"
#include "tuiapp.h"
#include "tuimain.h"
#include "vt.h"

namespace {

int failures = 0;

void check(const bool ok, const char* what)
{
	if (!ok) {
		std::printf("FAIL: %s\n", what);
		failures++;
	}
}

// ---- helpers ------------------------------------------------------------------------------

KeyEvent key(const Key k, const bool shift = false, const bool ctrl = false)
{
	return { k, 0, shift, ctrl };
}

KeyEvent character(const char32_t c, const bool ctrl = false)
{
	return { Key::Character, c, false, ctrl };
}

// All events in the bytes.
std::vector<Event> parseAll(const std::string& bytes)
{
	InputParser parser;
	parser.feed(bytes);
	std::vector<Event> events;
	while (auto event = parser.next()) {
		events.push_back(*event);
	}
	return events;
}

bool parsesTo(const std::string& bytes, const Event& expected)
{
	const std::vector<Event> events = parseAll(bytes);
	return events.size() == 1 && events[0] == expected;
}

bool sameContent(const Screen& a, const Screen& b)
{
	if (!(a.size() == b.size())) {
		return false;
	}
	for (int y = 0; y < a.size().rows; y++) {
		for (int x = 0; x < a.size().columns; x++) {
			if (!(a.at(x, y) == b.at(x, y))) {
				return false;
			}
		}
	}
	return true;
}

bool anyRowContains(const std::vector<std::string>& rows, const std::string& text)
{
	for (const std::string& row : rows) {
		if (row.find(text) != std::string::npos) {
			return true;
		}
	}
	return false;
}

std::vector<std::string> render(const TuiApp& app)
{
	Screen screen;
	app.draw(screen);
	return screen.plainRows();
}

Cell cellOf(const TuiApp& app, const Position position)
{
	return app.model()->board().cell(position).value_or(Cell::Empty);
}

// Clicks the middle of a board cell.
MouseEvent clickCell(const BoardLayout& layout, const Position cell)
{
	return { layout.column + cell.x * layout.cellWidth + layout.cellWidth / 2,
			 layout.row + cell.y * layout.cellHeight + layout.cellHeight / 2, MouseAction::Press, MouseButton::Left };
}

// Starts a game of the given mode on a fresh app (menu keys only, like a user would).
TuiApp startedApp(const Size size, const int leftPresses)
{
	TuiApp app(size);
	for (int i = 0; i < leftPresses; i++) {
		app.handle(key(Key::Left));   // 5 -> 4 -> 3 in a row
	}
	app.handle(key(Key::Enter));
	return app;
}

// ---- input parser -------------------------------------------------------------------------

void parserKeys()
{
	check(parsesTo("a", character(U'a')), "plain letter");
	check(parsesTo("\r", key(Key::Enter)), "CR is Enter");
	check(parsesTo("\n", key(Key::Enter)), "LF is Enter");
	check(parsesTo("\t", key(Key::Tab)), "tab");
	check(parsesTo("\x7f", key(Key::Backspace)), "DEL is Backspace");
	check(parsesTo("\x03", character(U'c', true)), "Ctrl+C arrives as a key");
	check(parsesTo("\x1b[A", key(Key::Up)), "CSI up");
	check(parsesTo("\x1b[B", key(Key::Down)), "CSI down");
	check(parsesTo("\x1b[C", key(Key::Right)), "CSI right");
	check(parsesTo("\x1b[D", key(Key::Left)), "CSI left");
	check(parsesTo("\x1bOA", key(Key::Up)), "SS3 up (application cursor mode)");
	check(parsesTo("\x1b[1;2C", key(Key::Right, true)), "Shift+Right");
	check(parsesTo("\x1b[1;5D", key(Key::Left, false, true)), "Ctrl+Left");
	check(parsesTo("\x1b[Z", key(Key::BackTab)), "Shift+Tab");
	check(parsesTo("\xc3\xa9", character(U'\u00e9')), "two byte UTF-8");
	check(parsesTo("\xe2\x82\xac", character(U'\u20ac')), "three byte UTF-8");
	check(parsesTo("\xf0\x9f\x99\x82", character(U'\U0001F642')), "four byte UTF-8");

	const std::vector<Event> two = parseAll("a\x1b[Ab");
	check(two.size() == 3 && two[0] == Event{ character(U'a') } && two[1] == Event{ key(Key::Up) } && two[2] == Event{ character(U'b') },
		  "several events in one read");
}

void parserIgnoredAndBroken()
{
	const std::vector<Event> afterDelete = parseAll("\x1b[3~x");
	check(afterDelete.size() == 1 && afterDelete[0] == Event{ character(U'x') }, "unknown CSI sequences are skipped");
	const std::vector<Event> afterFunction = parseAll("\x1bOPx");
	check(afterFunction.size() == 1 && afterFunction[0] == Event{ character(U'x') }, "F1 (SS3) is skipped");
	const std::vector<Event> afterStray = parseAll("\x80x");
	check(afterStray.size() == 1 && afterStray[0] == Event{ character(U'x') }, "a stray continuation byte is dropped");
	const std::vector<Event> afterBroken = parseAll("\xc3x");
	check(afterBroken.size() == 1 && afterBroken[0] == Event{ character(U'x') }, "a truncated UTF-8 character is dropped");
	const std::vector<Event> afterLegacyMouse = parseAll("\x1b[M !!x");
	check(afterLegacyMouse.size() == 1 && afterLegacyMouse[0] == Event{ character(U'x') }, "a legacy X10 mouse report is skipped whole");
}

void parserSplitInput()
{
	InputParser parser;
	parser.feed("\x1b");
	check(!parser.next() && parser.hasPartial(), "ESC alone waits");
	parser.feed("[");
	check(!parser.next() && parser.hasPartial(), "ESC [ waits");
	parser.feed("A");
	const auto up = parser.next();
	check(up && *up == Event{ key(Key::Up) } && !parser.hasPartial(), "the sequence completes when its last byte arrives");

	parser.feed("\x1b");
	check(!parser.next(), "a lone ESC is not reported at once");
	const auto escape = parser.flush();
	check(escape && *escape == Event{ key(Key::Escape) } && !parser.hasPartial(), "flush turns a lone ESC into the Escape key");

	parser.feed("\xe2\x82");
	check(!parser.next() && parser.hasPartial(), "half a UTF-8 character waits");
	parser.feed("\xac");
	const auto euro = parser.next();
	check(euro && *euro == Event{ character(U'\u20ac') }, "the character completes");

	parser.feed("\x1b[<0;1");
	check(!parser.next(), "half a mouse report waits");
	parser.feed("0;5M");
	const auto mouse = parser.next();
	check(mouse && *mouse == Event{ MouseEvent{ 9, 4, MouseAction::Press, MouseButton::Left } }, "the mouse report completes");

	parser.feed("\x1b[1;2");
	check(!parser.next(), "ESC [ 1 ; 2 waits");
	check(parser.flush() == Event{ key(Key::Escape) }, "an unfinished sequence flushes as Escape");
	check(parser.hasPartial(), "its remaining bytes stay buffered");
	const auto bracket = parser.next();
	check(bracket && *bracket == Event{ character(U'[') }, "and are read as ordinary characters");
}

void parserMouse()
{
	check(parsesTo("\x1b[<0;10;5M", MouseEvent{ 9, 4, MouseAction::Press, MouseButton::Left }), "left press, 1-based to 0-based");
	check(parsesTo("\x1b[<0;10;5m", MouseEvent{ 9, 4, MouseAction::Release, MouseButton::Left }), "left release");
	check(parsesTo("\x1b[<1;1;1M", MouseEvent{ 0, 0, MouseAction::Press, MouseButton::Middle }), "middle press");
	check(parsesTo("\x1b[<2;1;1M", MouseEvent{ 0, 0, MouseAction::Press, MouseButton::Right }), "right press");
	check(parsesTo("\x1b[<35;3;4M", MouseEvent{ 2, 3, MouseAction::Move, MouseButton::None }), "motion without a button");
	check(parsesTo("\x1b[<32;3;4M", MouseEvent{ 2, 3, MouseAction::Move, MouseButton::Left }), "motion with a button held");
	check(parsesTo("\x1b[<64;7;8M", MouseEvent{ 6, 7, MouseAction::WheelUp, MouseButton::None }), "wheel up");
	check(parsesTo("\x1b[<65;7;8M", MouseEvent{ 6, 7, MouseAction::WheelDown, MouseButton::None }), "wheel down");
}

// ---- screen and presenter -----------------------------------------------------------------

void presenterReproducesFrames()
{
	FakeTerminal terminal({ 20, 6 });
	Presenter presenter;
	Screen screen({ 20, 6 });

	const Style red{ Color::rgb(247, 118, 142), Color::rgb(0, 0, 0), true };
	const Style blueBackground{ Color{}, Color::hex(0x3d59a1) };
	const Style underlined{ Color::hex(0x9ece6a), Color{}, false, true };

	screen.text(0, 0, "hello", red);
	screen.text(3, 2, "w\u00f6rld \u2500\u2502", blueBackground);
	screen.put(19, 5, U'#', underlined);   // the very last cell
	screen.put(19, 0, U'>', underlined);   // the last column of the first row
	screen.put(0, 5, U'<', red);

	const std::string first = presenter.present(screen);
	terminal.write(first);
	check(sameContent(terminal.screen(), screen), "the first frame is reproduced, colors and styles included");

	// A few cells change: only those are written.
	screen.put(5, 3, U'X', red);
	screen.put(6, 3, U'O', blueBackground);
	screen.put(0, 0, U'J', red);
	const std::string second = presenter.present(screen);
	terminal.write(second);
	check(sameContent(terminal.screen(), screen), "a changed frame is reproduced");
	check(second.size() < first.size() / 2, "a few changed cells write much less than the whole frame");

	check(presenter.present(screen).empty(), "an unchanged frame writes nothing");

	// Back to default styles after a styled cell.
	screen.put(5, 3, U'.', Style{});
	terminal.write(presenter.present(screen));
	check(sameContent(terminal.screen(), screen), "styles are reset for the following plain cell");

	// A new size repaints everything, even over leftovers.
	Screen bigger({ 30, 8 });
	bigger.text(2, 2, "bigger", red);
	FakeTerminal resized({ 30, 8 });
	resized.write("leftover that must be cleared");
	resized.write(presenter.present(bigger));
	check(sameContent(resized.screen(), bigger), "a new size repaints everything over leftovers");

	// So does invalidate(), for a terminal that may have been scribbled on.
	resized.write("\x1b[1;1Hscribble");
	check(presenter.present(bigger).empty(), "without invalidate() the scribble would stay");
	presenter.invalidate();
	resized.write(presenter.present(bigger));
	check(sameContent(resized.screen(), bigger), "invalidate() repaints everything");

	// Frames of the same size across many random-ish changes stay in sync.
	Screen frame({ 20, 6 });
	Presenter pump;
	FakeTerminal view({ 20, 6 });
	unsigned seed = 12345;
	bool allMatched = true;
	for (int step = 0; step < 200; step++) {
		for (int change = 0; change < 5; change++) {
			seed = seed * 1103515245u + 12345u;
			const int x = static_cast<int>((seed >> 8) % 20);
			const int y = static_cast<int>((seed >> 16) % 6);
			const auto colorOf = [](const unsigned i) { return i == 0 ? Color{} : Color::rgb(static_cast<int>(i * 15), static_cast<int>(255 - i * 15), static_cast<int>(i * 7)); };
			frame.put(x, y, U'a' + (seed >> 24) % 26, Style{ colorOf((seed >> 4) % 17), colorOf((seed >> 12) % 17), (seed & 1) != 0, (seed & 2) != 0 });
		}
		view.write(pump.present(frame));
		allMatched = allMatched && sameContent(view.screen(), frame);
	}
	check(allMatched, "200 random frames stay in sync");
}

// ---- colors and themes ----------------------------------------------------------------------

void palette256Mapping()
{
	Screen screen({ 4, 1 });
	screen.put(0, 0, U'a', Style{ Color::hex(0xff0000), Color::hex(0x000000) });   // cube corners
	screen.put(1, 0, U'b', Style{ Color::hex(0x808080), Color::hex(0xffffff) });   // grey ramp
	screen.put(2, 0, U'c', Style{ Color::hex(0x5f87af), Color{} });                // exact cube color
	Presenter presenter(ColorDepth::Palette256);
	const std::string out = presenter.present(screen);
	check(out.find("38;5;196;48;5;16m") != std::string::npos, "red on black maps to the cube corners 196 and 16");
	check(out.find("38;5;244;48;5;231m") != std::string::npos, "mid grey maps to the grey ramp, white to the cube");
	check(out.find("38;5;67m") != std::string::npos, "an exact cube color maps to its own index");
	check(out.find("38;2;") == std::string::npos, "no true color sequences at this depth");

	Presenter truecolor;
	check(truecolor.present(screen).find("38;2;255;0;0;48;2;0;0;0m") != std::string::npos, "true color writes the RGB values");
}

void themeChoice()
{
	check(themeFor(ThemeChoice::Dark, "15;0").background == Theme::dark().background, "dark is dark whatever the environment says");
	check(themeFor(ThemeChoice::Light, "0;0").background == Theme::light().background, "light is light whatever the environment says");
	check(themeFor(ThemeChoice::Auto, "0;15").background == Theme::light().background, "COLORFGBG 0;15 is a light terminal");
	check(themeFor(ThemeChoice::Auto, "0;7").background == Theme::light().background, "COLORFGBG 0;7 is a light terminal");
	check(themeFor(ThemeChoice::Auto, "15;default;0").background == Theme::dark().background, "COLORFGBG with a middle field and a black background");
	check(themeFor(ThemeChoice::Auto, "15;0").background == Theme::dark().background, "COLORFGBG 15;0 is a dark terminal");
	check(themeFor(ThemeChoice::Auto, "").background == Theme::dark().background, "unknown is dark");
	check(themeFor(ThemeChoice::Auto, "garbage;x").background == Theme::dark().background, "unreadable is dark");
}

// Every cell of every page has a background of its own: the terminal's palette never shows through.
void everyCellIsPainted()
{
	for (const Theme& theme : { Theme::dark(), Theme::light() }) {
		for (const Size size : { Size{ 80, 24 }, Size{ 100, 40 }, Size{ 20, 5 } }) {
			TuiApp app(size, theme);
			Screen screen;
			app.draw(screen);
			bool menuPainted = true;
			for (int y = 0; y < size.rows; y++) {
				for (int x = 0; x < size.columns; x++) {
					menuPainted = menuPainted && !screen.at(x, y).style.background.isDefault();
				}
			}
			check(menuPainted, "the menu paints every cell");

			app.handle(key(Key::Enter));
			app.draw(screen);
			bool gamePainted = true;
			for (int y = 0; y < size.rows; y++) {
				for (int x = 0; x < size.columns; x++) {
					const ScreenCell& cell = screen.at(x, y);
					gamePainted = gamePainted && !cell.style.background.isDefault() && (cell.character == U' ' || !cell.style.foreground.isDefault());
				}
			}
			check(gamePainted, "the game (or the too-small notice) paints every cell, and every character has a text color");
		}
	}

	// Marks must be readable on both squares of the board.
	TuiApp app = startedApp({ 100, 40 }, 2);
	Screen screen;
	app.draw(screen);
	const Theme theme = Theme::dark();
	check(screen.at(0, 0).style.background == theme.background, "the margin outside the board is the theme background");
}

void runWithPalette256()
{
	FakeTerminal terminal({ 80, 24 });
	terminal.pushChar(U'q');
	Appearance appearance;
	appearance.depth = ColorDepth::Palette256;
	check(runApp(terminal, appearance) == 0, "runApp with 256 colors ends on q");
	check(terminal.output().find("38;5;") != std::string::npos && terminal.output().find("38;2;") == std::string::npos,
		  "the app writes 256-color sequences only");
	appearance.theme = Theme::light();
	appearance.depth = ColorDepth::TrueColor;
	FakeTerminal light({ 80, 24 });
	light.pushChar(U'q');
	runApp(light, appearance);
	check(light.screen().at(0, 0).style.background == Theme::light().background, "the light theme paints its own background");
}

void screenClipping()
{
	Screen screen({ 5, 2 });
	screen.text(3, 0, "abcdef", Style{});    // runs off the right edge
	screen.text(-2, 1, "abcdef", Style{});   // starts off the left edge
	screen.put(-1, -1, U'x', Style{});
	screen.put(5, 2, U'x', Style{});
	screen.fill(-3, -3, 20, 20, Style{});
	check(screen.plainRows().size() == 2, "drawing outside the screen does not resize it");
	Screen second({ 5, 2 });
	second.text(3, 0, "abcdef", Style{});
	second.text(-2, 1, "abcdef", Style{});
	check(second.plainRows()[0] == "   ab", "text is cut at the right edge");
	check(second.plainRows()[1] == "cdef", "text is cut at the left edge");
}

// ---- the app ------------------------------------------------------------------------------

void menu()
{
	TuiApp app({ 80, 24 });
	check(!app.inGame() && !app.finished(), "starts in the menu");
	check(app.setup().mode == GameMode::FiveInARow, "the default is five in a row");
	const std::vector<std::string> rows = render(app);
	check(anyRowContains(rows, "TIC-TAC-TOE"), "the menu has a title");
	check(anyRowContains(rows, "5 in a row"), "the menu shows the rules");
	check(anyRowContains(rows, "[ Start game ]"), "the menu has a start button");

	app.handle(key(Key::Right));
	check(app.setup().mode == GameMode::FiveInARow, "the mode does not go past five");
	app.handle(key(Key::Left));
	check(app.setup().mode == GameMode::FourInARow && app.setup().width == 15 && app.setup().height == 15,
		  "Left picks four in a row with its default board");

	app.handle(key(Key::Down));
	app.handle(key(Key::Right));
	app.handle(key(Key::Right));
	check(app.setup().width == 17, "Right on the width row widens the board");
	app.handle(key(Key::Right, true));
	check(app.setup().width == 22, "Shift+Right changes by five");
	app.handle(key(Key::Left, true));
	app.handle(key(Key::Left, true));
	app.handle(key(Key::Left, true));
	app.handle(key(Key::Left, true));
	check(app.setup().width == 4, "the width stops at the winning length");
	app.handle(key(Key::Down));
	app.handle(key(Key::Right, true));
	check(app.setup().height == 20, "the height row works the same");
	app.handle(key(Key::Down));
	app.handle(key(Key::Right));
	check(!app.setup().humanStarts, "the first move row toggles who starts");
	for (int i = 0; i < 4; i++) {
		app.handle(key(Key::Up));   // starter, height, width, rules, and around to the start button
	}
	app.handle(key(Key::Left));
	check(app.setup().mode == GameMode::FourInARow && !app.inGame(), "Left on the start button changes nothing");
	app.handle(key(Key::Down));   // wraps to the rules row
	app.handle(key(Key::Left));
	check(app.setup().mode == GameMode::ThreeInARow, "the focus wraps from the start button to the rules row");

	TuiApp three({ 80, 24 });
	three.handle(key(Key::Left));
	three.handle(key(Key::Left));
	check(three.setup().mode == GameMode::ThreeInARow, "Left twice picks three in a row");
	three.handle(key(Key::Down));
	three.handle(key(Key::Right));
	check(!three.setup().humanStarts && three.setup().width == 3, "navigation skips the fixed size rows");
	check(anyRowContains(render(three), "(fixed)"), "the fixed size rows say so");

	TuiApp quitting({ 80, 24 });
	quitting.handle(character(U'q'));
	check(quitting.finished(), "q quits from the menu");
	TuiApp escaping({ 80, 24 });
	escaping.handle(key(Key::Escape));
	check(escaping.finished(), "Escape quits from the menu");
	TuiApp interrupted({ 80, 24 });
	interrupted.handle(character(U'c', true));
	check(interrupted.finished(), "Ctrl+C quits");
	TuiApp closed({ 80, 24 });
	closed.handle(ClosedEvent{});
	check(closed.finished(), "a closed terminal quits");
}

void menuMouse()
{
	TuiApp app({ 80, 24 });
	// The menu is 40 x 12 and centered: left column 20, top row 6. Rows are at 2, 3, 4, 5 and 8.
	const int left = 20;
	const int top = 6;
	app.handle(MouseEvent{ left + 14, top + 2, MouseAction::Press, MouseButton::Left });   // '<' of the rules
	check(app.setup().mode == GameMode::FourInARow, "clicking the left arrow steps back");
	app.handle(MouseEvent{ left + 32, top + 2, MouseAction::Press, MouseButton::Left });   // '>'
	check(app.setup().mode == GameMode::FiveInARow, "clicking the right arrow steps forward");
	app.handle(MouseEvent{ left + 32, top + 3, MouseAction::Press, MouseButton::Left });
	check(app.setup().width == 36, "the arrows of the width row work");
	app.handle(MouseEvent{ left + 5, top + 1, MouseAction::Press, MouseButton::Left });
	check(!app.inGame(), "clicking elsewhere does nothing");
	app.handle(MouseEvent{ left + 20, top + 8, MouseAction::Press, MouseButton::Left });
	check(app.inGame(), "clicking the start button starts the game");
}

void gameStartsAndPlays()
{
	TuiApp app = startedApp({ 100, 40 }, 2);   // three in a row
	check(app.inGame() && app.model() != nullptr, "Enter starts the game");
	check(app.model()->rules() == GameRules::threeInARow(), "the game uses the chosen rules");
	check(app.model()->board().history().empty(), "the human opens by default");
	check(anyRowContains(render(app), "Tic-Tac-Toe: 3 in a row on 3 x 3"), "the title names the rules");
	check(anyRowContains(render(app), "Your move"), "the status line asks for a move");

	const auto layout = app.boardLayout();
	check(layout && layout->cellWidth == 6 && layout->cellHeight == 3, "a 3 x 3 board gets the biggest cells in 100 x 40");

	// The cursor starts visible in the middle, so Enter places on the middle cell.
	app.handle(key(Key::Enter));
	check(app.model()->board().history().size() == 2, "Enter places the human mark and the AI answers");
	check(cellOf(app, { 1, 1 }) == Cell::Naught, "the cursor starts in the middle");
	app.handle(key(Key::Enter));
	check(app.model()->board().history().size() == 2, "placing on an occupied cell changes nothing");
	check(anyRowContains(render(app), "That cell is taken."), "and says so");

	// The marks are drawn: the human's O in the middle cell, at the middle of its character block.
	Screen screen;
	app.draw(screen);
	const int markColumn = layout->column + 1 * layout->cellWidth + (layout->cellWidth - 1) / 2;
	const int markRow = layout->row + 1 * layout->cellHeight + (layout->cellHeight - 1) / 2;
	check(screen.at(markColumn, markRow).character == U'O', "the human's mark is drawn in its cell");
	check(screen.at(markColumn, markRow).style.foreground == Theme::dark().human, "in the human's color");
	const Move reply = *app.model()->board().lastMove();
	const int replyColumn = layout->column + reply.position.x * layout->cellWidth + (layout->cellWidth - 1) / 2;
	const int replyRow = layout->row + reply.position.y * layout->cellHeight + (layout->cellHeight - 1) / 2;
	check(screen.at(replyColumn, replyRow).character == U'X', "the AI's mark is drawn");
	check(screen.at(replyColumn - 1, replyRow).character == U'[' && screen.at(replyColumn + 1, replyRow).character == U']',
		  "the last move is in brackets");

	// Back to the menu and out.
	app.handle(character(U'm'));
	check(!app.inGame() && app.model() == nullptr, "m returns to the menu");
	app.handle(key(Key::Enter));
	check(app.inGame() && app.model()->board().history().empty(), "starting again gives a fresh game");
	app.handle(key(Key::Escape));
	check(!app.inGame(), "Escape returns to the menu");
	app.handle(key(Key::Enter));
	app.handle(character(U'q'));
	check(app.finished(), "q quits from the game");
}

void aiOpensWhenHumanDoesNotStart()
{
	TuiApp app({ 100, 40 });
	app.handle(key(Key::Left));
	app.handle(key(Key::Left));
	app.handle(key(Key::Down));
	app.handle(key(Key::Right));   // the AI starts
	app.handle(key(Key::Enter));
	check(app.inGame(), "game started");
	check(app.model()->board().history().size() == 1 && app.model()->board().history()[0].mark == Mark::Cross,
		  "the AI opens when the human does not start");
}

void keyboardCursor()
{
	TuiApp app = startedApp({ 100, 40 }, 2);
	app.handle(key(Key::Up));
	app.handle(key(Key::Left));
	app.handle(key(Key::Left));   // clamped at the edge
	app.handle(key(Key::Up));
	app.handle(key(Key::Enter));
	check(cellOf(app, { 0, 0 }) == Cell::Naught, "arrows move the cursor, clamped to the board");
	app.handle(key(Key::Down));
	app.handle(key(Key::Down));
	app.handle(key(Key::Down));
	app.handle(key(Key::Right));
	app.handle(key(Key::Right));
	app.handle(key(Key::Right));
	Screen screen;
	app.draw(screen);
	const BoardLayout layout = *app.boardLayout();
	check(screen.at(layout.column + 2 * layout.cellWidth, layout.row + 2 * layout.cellHeight).style.background == Theme::dark().highlight,
		  "the cursor cell is highlighted");
}

// Every character of every cell block hits that cell, for several terminal sizes and layouts.
void mouseMapping()
{
	struct Case {
		Size terminal;
		int leftPresses;   // 2: three in a row, 1: four in a row, 0: five in a row
		int expectedCellWidth;
		int expectedCellHeight;
	};
	const Case cases[] = {
		{ { 100, 40 }, 2, 6, 3 },   // 3 x 3: 18 x 9
		{ { 100, 40 }, 1, 4, 2 },   // 15 x 15: 60 x 30
		{ { 120, 32 }, 1, 3, 1 },   // 15 x 15 does not fit 4 x 2 (30 rows), 3 x 1 does: 45 x 15
		{ { 80, 30 }, 0, 2, 1 },    // 35 x 25: only 2 x 1 fits
	};
	for (const Case& c : cases) {
		TuiApp probe = startedApp(c.terminal, c.leftPresses);
		const auto layout = probe.boardLayout();
		check(layout && layout->cellWidth == c.expectedCellWidth && layout->cellHeight == c.expectedCellHeight,
			  "the biggest cell size that fits is chosen");
		if (!layout) {
			continue;
		}
		const Grid grid = probe.model()->board().grid();
		bool allHit = true;
		for (int y = 0; y < grid.height(); y += (grid.height() > 5 ? 7 : 1)) {
			for (int x = 0; x < grid.width(); x += (grid.width() > 5 ? 6 : 1)) {
				for (int dy = 0; dy < layout->cellHeight; dy++) {
					for (int dx = 0; dx < layout->cellWidth; dx++) {
						TuiApp app = startedApp(c.terminal, c.leftPresses);
						app.handle(MouseEvent{ layout->column + x * layout->cellWidth + dx, layout->row + y * layout->cellHeight + dy,
											   MouseAction::Press, MouseButton::Left });
						const auto cell = app.model()->board().cell({ x, y });
						allHit = allHit && cell && *cell == Cell::Naught;
					}
				}
			}
		}
		check(allHit, "every character of a cell block hits that cell");

		// Just outside the board: nothing happens.
		TuiApp app = startedApp(c.terminal, c.leftPresses);
		const int right = layout->column + grid.width() * layout->cellWidth;
		const int bottom = layout->row + grid.height() * layout->cellHeight;
		app.handle(MouseEvent{ right, layout->row, MouseAction::Press, MouseButton::Left });
		app.handle(MouseEvent{ layout->column, bottom, MouseAction::Press, MouseButton::Left });
		app.handle(MouseEvent{ layout->column - 1, layout->row, MouseAction::Press, MouseButton::Left });
		app.handle(MouseEvent{ layout->column, layout->row - 1, MouseAction::Press, MouseButton::Left });
		app.handle(MouseEvent{ layout->column, layout->row, MouseAction::Press, MouseButton::Right });
		app.handle(MouseEvent{ layout->column, layout->row, MouseAction::Release, MouseButton::Left });
		check(app.model()->board().history().empty(), "clicks outside the board and other buttons do nothing");
	}
}

void mouseHover()
{
	TuiApp app = startedApp({ 100, 40 }, 2);
	const BoardLayout layout = *app.boardLayout();
	app.handle(MouseEvent{ layout.column + 2 * layout.cellWidth + 1, layout.row + 0 * layout.cellHeight + 1, MouseAction::Move, MouseButton::None });
	Screen screen;
	app.draw(screen);
	check(screen.at(layout.column + 2 * layout.cellWidth, layout.row).style.background == Theme::dark().highlight, "hovering highlights the cell");
	check(screen.at(layout.column + 1 * layout.cellWidth, layout.row + 1 * layout.cellHeight).style.background == Theme::dark().highlight,
		  "the keyboard cursor is shown as well");
	app.handle(MouseEvent{ layout.column + 2 * layout.cellWidth + 1, layout.row + 1, MouseAction::Press, MouseButton::Left });
	app.draw(screen);
	check(screen.at(layout.column + 1 * layout.cellWidth, layout.row + 1 * layout.cellHeight).style.background != Theme::dark().highlight,
		  "a mouse click hides the keyboard cursor");
	app.handle(key(Key::Left));
	app.draw(screen);
	check(screen.at(layout.column + 0 * layout.cellWidth, layout.row + 1 * layout.cellHeight).style.background == Theme::dark().highlight,
		  "a key press shows it again");
}

void tooSmallAndResize()
{
	TuiApp app = startedApp({ 60, 20 }, 0);   // 35 x 25 needs 70 x 28
	check(app.inGame() && !app.boardLayout(), "a board that does not fit has no layout");
	check(anyRowContains(render(app), "too small"), "the terminal is said to be too small");
	check(anyRowContains(render(app), "Need 70 x 28"), "with the size it would need");
	app.handle(key(Key::Enter));
	app.handle(MouseEvent{ 10, 10, MouseAction::Press, MouseButton::Left });
	check(app.model()->board().history().empty(), "nothing can be placed on a board that is not shown");

	app.handle(ResizeEvent{ { 100, 40 } });
	check(app.boardLayout().has_value(), "growing the terminal brings the board back");
	check(!anyRowContains(render(app), "too small"), "and the message goes away");
	app.handle(ResizeEvent{ { 50, 10 } });
	check(!app.boardLayout().has_value(), "shrinking it hides the board again");
	app.handle(character(U'm'));
	check(!app.inGame(), "the menu is reachable from the too small screen");
	app.handle(ResizeEvent{ { 10, 4 } });
	Screen screen;
	app.draw(screen);
	check(screen.size() == Size{ 10, 4 }, "even a tiny terminal can be drawn on");
}

void fullGameVersusTheAi()
{
	for (int round = 0; round < 20; round++) {
		TuiApp app = startedApp({ 100, 40 }, 2);
		const BoardLayout layout = *app.boardLayout();
		const Board& board = app.model()->board();
		int guard = 0;
		while (board.status() == GameStatus::InProgress && guard++ < 20) {
			for (size_t i = 0; i < board.grid().cellCount(); i++) {
				if (board.cellAt(i) == Cell::Empty) {
					app.handle(clickCell(layout, board.grid().position(i)));
					break;
				}
			}
		}
		check(board.status() != GameStatus::InProgress, "a game against the AI ends");
		const std::vector<std::string> rows = render(app);
		check(anyRowContains(rows, "Press n for a new game."), "the end of the game is announced");
		check(!anyRowContains(rows, "Internal error"), "no fault during a game");

		// Clicking on after the end is refused politely.
		app.handle(clickCell(layout, { 0, 0 }));
		check(anyRowContains(render(app), "game is over") || anyRowContains(render(app), "taken"), "moves after the end are rejected");

		app.handle(character(U'n'));
		check(app.model()->board().history().empty() && app.model()->board().status() == GameStatus::InProgress,
			  "n starts a new game with the same rules");
	}
}

void winningCellsAreMarked()
{
	// Play a 3 x 3 game until somebody wins, then look for the yellow cells.
	bool seenWin = false;
	for (int round = 0; round < 50 && !seenWin; round++) {
		TuiApp app = startedApp({ 100, 40 }, 2);
		const BoardLayout layout = *app.boardLayout();
		const Board& board = app.model()->board();
		for (int guard = 0; guard < 20 && board.status() == GameStatus::InProgress; guard++) {
			for (size_t i = 0; i < board.grid().cellCount(); i++) {
				if (board.cellAt(i) == Cell::Empty) {
					app.handle(clickCell(layout, board.grid().position(i)));
					break;
				}
			}
		}
		if (board.status() != GameStatus::Won) {
			continue;
		}
		seenWin = true;
		Screen screen;
		app.draw(screen);
		int yellowCells = 0;
		for (const Position cell : board.winningCells()) {
			if (screen.at(layout.column + cell.x * layout.cellWidth, layout.row + cell.y * layout.cellHeight).style.background == Theme::dark().winBackground) {
				yellowCells++;
			}
		}
		check(yellowCells == 3 && board.winningCells().size() == 3, "the three winning cells are highlighted");
		check(anyRowContains(render(app), "You won!") || anyRowContains(render(app), "The computer won."), "the winner is announced");
	}
	check(seenWin, "one of 50 games ended with a win");
}

// ---- the loop on a fake terminal ----------------------------------------------------------

void runLoop()
{
	FakeTerminal terminal({ 100, 40 });
	terminal.pushKey(Key::Left);
	terminal.pushKey(Key::Left);
	terminal.pushKey(Key::Enter);       // start a 3 x 3 game
	terminal.pushKey(Key::Enter);       // the cursor starts in the middle: place there
	const int result = runApp(terminal);   // the script ends: ClosedEvent

	check(result == 0, "runApp returns 0 when the terminal closes");
	const std::string& output = terminal.output();
	check(output.starts_with(vt::enterApp), "the app mode is entered first");
	check(output.ends_with(vt::leaveApp), "and always left at the end");
	check(anyRowContains(terminal.rows(), "Tic-Tac-Toe: 3 in a row on 3 x 3"), "the last frame is on the screen");

	// Count the marks inside the board's area (the status line has an O of its own).
	const BoardLayout layout = *startedApp({ 100, 40 }, 2).boardLayout();
	int marks = 0;
	for (int y = layout.row; y < layout.row + 3 * layout.cellHeight; y++) {
		for (int x = layout.column; x < layout.column + 3 * layout.cellWidth; x++) {
			const char32_t c = terminal.screen().at(x, y).character;
			marks += (c == U'O' || c == U'X') ? 1 : 0;
		}
	}
	check(marks == 2, "one human mark and the AI's answer are on the screen");
}

void runLoopResizeAndMouse()
{
	FakeTerminal terminal({ 100, 40 });
	terminal.pushKey(Key::Left);
	terminal.pushKey(Key::Left);
	terminal.pushKey(Key::Enter);
	terminal.pushResize({ 60, 20 });   // the board is now smaller, and the terminal's content is lost
	terminal.pushMouse(MouseAction::Move, 3, 3, MouseButton::None);
	terminal.pushMouse(MouseAction::Move, 4, 3, MouseButton::None);
	terminal.pushMouse(MouseAction::Move, 5, 3, MouseButton::None);
	const int result = runApp(terminal);
	check(result == 0, "runApp survives resizes and mouse bursts");

	// What the terminal shows is exactly the app's frame at the new size.
	TuiApp expected({ 100, 40 });
	expected.handle(key(Key::Left));
	expected.handle(key(Key::Left));
	expected.handle(key(Key::Enter));
	expected.handle(ResizeEvent{ { 60, 20 } });
	expected.handle(MouseEvent{ 3, 3, MouseAction::Move, MouseButton::None });
	expected.handle(MouseEvent{ 4, 3, MouseAction::Move, MouseButton::None });
	expected.handle(MouseEvent{ 5, 3, MouseAction::Move, MouseButton::None });
	Screen screen;
	expected.draw(screen);
	check(sameContent(terminal.screen(), screen), "the terminal shows the frame of the same events, also after a resize");
}

void runLoopQuitsOnInput()
{
	FakeTerminal terminal;
	terminal.pushChar(U'q');
	terminal.pushKey(Key::Enter);   // never read
	check(runApp(terminal) == 0, "q ends the loop");
	check(terminal.output().ends_with(vt::leaveApp), "the terminal is restored");

	FakeTerminal idle;
	idle.pushMouse(MouseAction::Move, 0, 0, MouseButton::None);
	check(runApp(idle) == 0, "a script of mouse moves ends too");
	check(idle.output().size() > vt::enterApp.size() + vt::leaveApp.size(), "and the menu was drawn");
}

}   // namespace

int main()
{
	parserKeys();
	parserIgnoredAndBroken();
	parserSplitInput();
	parserMouse();
	presenterReproducesFrames();
	screenClipping();
	palette256Mapping();
	themeChoice();
	everyCellIsPainted();
	runWithPalette256();
	menu();
	menuMouse();
	gameStartsAndPlays();
	aiOpensWhenHumanDoesNotStart();
	keyboardCursor();
	mouseMapping();
	mouseHover();
	tooSmallAndResize();
	fullGameVersusTheAi();
	winningCellsAreMarked();
	runLoop();
	runLoopResizeAndMouse();
	runLoopQuitsOnInput();

	if (failures == 0) {
		std::printf("all tui tests passed\n");
	}
	return failures == 0 ? 0 : 1;
}
