#ifndef TUIAPP_H
#define TUIAPP_H

#include <memory>
#include <optional>
#include <string>

#include <gamemodel.h>
#include <gamesetup.h>
#include <gridgeometry.h>

#include "screen.h"
#include "terminal.h"
#include "theme.h"

// How the board sits on the screen: a cell is cellWidth columns by cellHeight rows, the board's
// top left character is at (column, row).
struct BoardLayout {
	int cellWidth;
	int cellHeight;
	int column;
	int row;
};

// The whole frontend as a state machine: events go in, a frame comes out. It does no terminal
// I/O itself (see run() in tuimain.h), so tests can drive it directly or through a FakeTerminal.
// Like the other frontends it keeps no copy of the game: it draws straight from model->board().
class TuiApp {
	enum class Page { Menu, Game };

	// The menu rows, in navigation order.
	enum MenuRow { ModeRow, WidthRow, HeightRow, StarterRow, StartRow, MenuRowCount };

	Theme m_theme;
	Size m_size;
	Page m_page = Page::Menu;
	GameSetup m_setup;                         // remembered between games
	int m_menuFocus = ModeRow;
	std::unique_ptr<GameModel> m_model;        // only while in a game
	// Pixel geometry of the board in a virtual space where a cell is a square: x counts columns
	// times cellHeight and y counts rows times cellWidth. Character cells are about twice as
	// high as wide, so this is how a 4 x 2 character cell becomes square for GridGeometry.
	std::unique_ptr<GridGeometry> m_geometry;
	std::optional<BoardLayout> m_layout;       // empty when the board does not fit the terminal
	bool m_cursorVisible = true;               // hidden by a mouse click on the board, shown by a key
	std::string m_message;                     // the last rejected move or error, shown under the board
	bool m_finished = false;

	void handleKey(const KeyEvent& key);
	void handleMouse(const MouseEvent& mouse);
	void menuKey(const KeyEvent& key);
	void menuMouse(const MouseEvent& mouse);
	void gameKey(const KeyEvent& key);
	void gameMouse(const MouseEvent& mouse);

	[[nodiscard]] bool rowEnabled(int row) const;
	void moveMenuFocus(int direction);
	void adjust(int row, int steps);
	void startGame();
	void backToMenu();
	void newGame();
	void relayout();
	void place(Position position);
	void applyResult(const std::expected<TurnResult, GameError>& result);

	void drawMenu(Screen& screen) const;
	void drawGame(Screen& screen) const;

public:
	explicit TuiApp(Size size, const Theme& theme = Theme::dark());

	void handle(const Event& event);
	// Draws the whole frame. The screen is resized to the terminal size first.
	void draw(Screen& screen) const;
	[[nodiscard]] bool finished() const { return m_finished; }

	[[nodiscard]] bool inGame() const { return m_page == Page::Game; }
	[[nodiscard]] const GameSetup& setup() const { return m_setup; }
	// Null in the menu.
	[[nodiscard]] const GameModel* model() const { return m_model.get(); }
	// Where the board is drawn; empty in the menu and when the terminal is too small.
	[[nodiscard]] auto boardLayout() const -> std::optional<BoardLayout> { return m_layout; }
};

#endif // TUIAPP_H
