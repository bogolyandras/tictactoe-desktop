#include "tuiapp.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace {

// The human plays Naught, the AI Cross (see GameModel).
constexpr Cell HumanCell = Cell::Naught;

// Cell sizes in characters, biggest first: the first one that fits the terminal is used.
// A character is about twice as high as wide, so 4 x 2 and 6 x 3 are roughly square, and the two
// small ones are what lets the default 35 x 25 board fit an ordinary terminal.
struct CellSize {
	int width;
	int height;
};
constexpr std::array<CellSize, 4> CellSizes{ { { 6, 3 }, { 4, 2 }, { 3, 1 }, { 2, 1 } } };

// Rows of the terminal the game uses besides the board: the title on top, and a status and a hint
// line below.
constexpr int ChromeRows = 3;

// Menu geometry, relative to the top left of the centered menu panel.
constexpr int MenuWidth = 40;
constexpr int MenuHeight = 12;
constexpr int LabelOffset = 2;
constexpr int LeftArrowOffset = 14;
constexpr int ValueOffset = 16;
constexpr int ValueWidth = 15;
constexpr int RightArrowOffset = 32;
constexpr int StartButtonOffset = 13;
constexpr std::array<int, 5> MenuRowOffsets{ 2, 3, 4, 5, 8 };   // indexed by the menu row

struct Origin {
	int column;
	int row;
};

Origin menuOrigin(const Size size)
{
	return { std::max(0, (size.columns - MenuWidth) / 2), std::max(0, (size.rows - MenuHeight) / 2) };
}

int textWidth(const std::string_view utf8)
{
	return static_cast<int>(decodeUtf8(utf8).size());
}

void drawCentered(Screen& screen, const int row, const std::string_view text, const Style style)
{
	screen.text(std::max(0, (screen.size().columns - textWidth(text)) / 2), row, text, style);
}

std::string describeRejection(const GameError& error)
{
	switch (error.kind) {
	case GameErrorKind::CellOccupied: return "That cell is taken.";
	case GameErrorKind::GameOver: return "The game is over. Press n for a new game.";
	case GameErrorKind::NotYourTurn: return "Not your turn.";
	case GameErrorKind::OutOfBounds: return "That is outside of the board.";
	default: return describe(error);
	}
}

// The text styles of a theme. Every one has a background, so the whole screen is painted.
struct Styles {
	Style plain;
	Style title;
	Style dim;
	Style focus;
	Style warning;

	explicit Styles(const Theme& theme) :
		plain{ theme.text, theme.background },
		title{ theme.title, theme.background, true },
		dim{ theme.dim, theme.background },
		focus{ theme.focusText, theme.focusBackground, true },
		warning{ theme.warning, theme.background }
	{}
};

}   // namespace

TuiApp::TuiApp(const Size size, const Theme& theme) :
	m_theme{ theme },
	m_size{ size }
{}

void TuiApp::handle(const Event& event)
{
	if (const auto* key = std::get_if<KeyEvent>(&event)) {
		handleKey(*key);
	}
	else if (const auto* mouse = std::get_if<MouseEvent>(&event)) {
		handleMouse(*mouse);
	}
	else if (const auto* resize = std::get_if<ResizeEvent>(&event)) {
		m_size = resize->size;
		relayout();
	}
	else {
		m_finished = true;   // ClosedEvent
	}
}

void TuiApp::handleKey(const KeyEvent& key)
{
	if (key.key == Key::Character && key.ctrl && key.character == U'c') {
		m_finished = true;
		return;
	}
	if (m_page == Page::Menu) {
		menuKey(key);
	}
	else {
		gameKey(key);
	}
}

void TuiApp::handleMouse(const MouseEvent& mouse)
{
	if (m_page == Page::Menu) {
		menuMouse(mouse);
	}
	else {
		gameMouse(mouse);
	}
}

// ---- menu ------------------------------------------------------------------------------------

bool TuiApp::rowEnabled(const int row) const
{
	// 3 in a row is always played on 3 x 3.
	return !((row == WidthRow || row == HeightRow) && m_setup.mode == GameMode::ThreeInARow);
}

void TuiApp::moveMenuFocus(const int direction)
{
	int row = m_menuFocus;
	for (int tries = 0; tries < MenuRowCount; tries++) {
		row = (row + direction + MenuRowCount) % MenuRowCount;
		if (rowEnabled(row)) {
			m_menuFocus = row;
			return;
		}
	}
}

void TuiApp::adjust(const int row, const int steps)
{
	const GameRules rules = m_setup.rules();
	const SideRange range = sideRange(m_setup.mode);
	switch (row) {
	case ModeRow: {
		const int mode = std::clamp(static_cast<int>(m_setup.mode) + (steps > 0 ? 1 : -1), 0, 2);
		if (mode != static_cast<int>(m_setup.mode)) {
			m_setup = withMode(m_setup, static_cast<GameMode>(mode));
		}
		break;
	}
	case WidthRow:
		m_setup.width = std::clamp(rules.width + steps, range.min, range.max);
		break;
	case HeightRow:
		m_setup.height = std::clamp(rules.height + steps, range.min, range.max);
		break;
	case StarterRow:
		m_setup.humanStarts = !m_setup.humanStarts;
		break;
	default:
		break;
	}
}

void TuiApp::menuKey(const KeyEvent& key)
{
	const int step = key.shift ? 5 : 1;
	switch (key.key) {
	case Key::Up:
	case Key::BackTab:
		moveMenuFocus(-1);
		break;
	case Key::Down:
	case Key::Tab:
		moveMenuFocus(1);
		break;
	case Key::Left:
		adjust(m_menuFocus, -step);
		break;
	case Key::Right:
		adjust(m_menuFocus, step);
		break;
	case Key::Enter:
		startGame();
		break;
	case Key::Escape:
		m_finished = true;
		break;
	case Key::Character:
		if (key.character == U'q') {
			m_finished = true;
		}
		else if (key.character == U' ') {
			if (m_menuFocus == StartRow) {
				startGame();
			}
			else {
				adjust(m_menuFocus, 1);
			}
		}
		break;
	case Key::Backspace:
		break;
	}
}

void TuiApp::menuMouse(const MouseEvent& mouse)
{
	if (mouse.action != MouseAction::Press || mouse.button != MouseButton::Left) {
		return;
	}
	const Origin origin = menuOrigin(m_size);
	if (mouse.column < origin.column || mouse.column >= origin.column + MenuWidth) {
		return;
	}
	for (int row = 0; row < MenuRowCount; row++) {
		if (mouse.row != origin.row + MenuRowOffsets[row] || !rowEnabled(row)) {
			continue;
		}
		m_menuFocus = row;
		const int x = mouse.column - origin.column;
		if (row == StartRow) {
			startGame();
		}
		else if (std::abs(x - LeftArrowOffset) <= 1) {
			adjust(row, -1);
		}
		else if (std::abs(x - RightArrowOffset) <= 1) {
			adjust(row, 1);
		}
		return;
	}
}

void TuiApp::drawMenu(Screen& screen) const
{
	const Styles styles(m_theme);
	const Origin origin = menuOrigin(m_size);
	const GameRules rules = m_setup.rules();

	screen.text(origin.column + LabelOffset, origin.row, "TIC-TAC-TOE", styles.title);
	screen.text(origin.column + LabelOffset, origin.row + 1, "Get your marks in a row.", styles.dim);

	struct Line {
		std::string label;
		std::string value;
	};
	const std::array<Line, StartRow> lines{ {
		{ "Rules", std::to_string(rules.winLength) + " in a row" },
		{ "Width", std::to_string(rules.width) },
		{ "Height", std::to_string(rules.height) },
		{ "First move", m_setup.humanStarts ? "You (O)" : "Computer (X)" },
	} };

	for (int row = 0; row < StartRow; row++) {
		const int y = origin.row + MenuRowOffsets[row];
		const bool enabled = rowEnabled(row);
		const bool focused = m_menuFocus == row;
		const Style style = !enabled ? styles.dim : focused ? styles.focus : styles.plain;
		if (focused) {
			screen.fill(origin.column, y, MenuWidth, 1, styles.focus);
		}
		screen.text(origin.column + LabelOffset, y, lines[row].label, style);
		std::string value = lines[row].value;
		if (!enabled) {
			value += " (fixed)";
		}
		const int valueColumn = origin.column + ValueOffset + std::max(0, (ValueWidth - textWidth(value)) / 2);
		screen.text(valueColumn, y, value, style);
		if (enabled) {
			screen.text(origin.column + LeftArrowOffset, y, "<", style);
			screen.text(origin.column + RightArrowOffset, y, ">", style);
		}
	}

	const int startY = origin.row + MenuRowOffsets[StartRow];
	screen.text(origin.column + StartButtonOffset, startY, "[ Start game ]", m_menuFocus == StartRow ? styles.focus : styles.title);

	screen.text(origin.column + LabelOffset, origin.row + 10, "Up/Down: select   Left/Right: change", styles.dim);
	screen.text(origin.column + LabelOffset, origin.row + 11, "Shift: by 5   Enter: start   q: quit", styles.dim);
}

// ---- game ------------------------------------------------------------------------------------

void TuiApp::startGame()
{
	try {
		m_model = std::make_unique<GameModel>(m_setup.rules());
	}
	catch (const std::invalid_argument&) {
		m_model.reset();
		return;   // cannot happen: GameSetup::rules() is always valid
	}
	m_geometry = std::make_unique<GridGeometry>(m_model->board().grid());
	m_page = Page::Game;
	m_cursorVisible = true;
	m_message.clear();
	relayout();
	// Applies the starting side: lets the AI open when the human does not start.
	applyResult(m_model->setHumanStarts(m_setup.humanStarts));
}

void TuiApp::backToMenu()
{
	m_page = Page::Menu;
	m_geometry.reset();
	m_model.reset();
	m_layout.reset();
	m_message.clear();
}

void TuiApp::newGame()
{
	m_message.clear();
	m_cursorVisible = true;
	applyResult(m_model->newGame());
}

void TuiApp::relayout()
{
	m_layout.reset();
	if (!m_geometry) {
		return;
	}
	const Grid& grid = m_geometry->grid();
	const int availableRows = m_size.rows - ChromeRows;
	for (const CellSize& cell : CellSizes) {
		const int boardColumns = grid.width() * cell.width;
		const int boardRows = grid.height() * cell.height;
		if (boardColumns > m_size.columns || boardRows > availableRows) {
			continue;
		}
		m_layout = BoardLayout{ cell.width, cell.height, (m_size.columns - boardColumns) / 2,
								1 + (availableRows - boardRows) / 2 };
		// A cell is cellWidth * cellHeight square units: x counts columns * cellHeight, y rows * cellWidth.
		const float unit = static_cast<float>(cell.width * cell.height);
		m_geometry->changeSize(static_cast<float>(grid.width()) * unit, static_cast<float>(grid.height()) * unit);
		return;
	}
}

void TuiApp::place(const Position position)
{
	m_message.clear();
	applyResult(m_model->placeHuman(position));
}

void TuiApp::applyResult(const std::expected<TurnResult, GameError>& result)
{
	if (result) {
		return;   // the board holds the new state, and the status line reads it from there
	}
	if (result.error().isRejectedHumanMove()) {
		m_message = describeRejection(result.error());
	}
	else {
		m_message = "Internal error: " + describe(result.error()) + ". Press n for a new game.";
	}
}

void TuiApp::gameKey(const KeyEvent& key)
{
	const bool wasHidden = !m_cursorVisible;
	m_cursorVisible = true;
	switch (key.key) {
	case Key::Up:
		m_geometry->moveCursor(0, -1);
		break;
	case Key::Down:
		m_geometry->moveCursor(0, 1);
		break;
	case Key::Left:
		m_geometry->moveCursor(-1, 0);
		break;
	case Key::Right:
		m_geometry->moveCursor(1, 0);
		break;
	case Key::Enter:
		if (!wasHidden && m_layout) {
			place(m_geometry->cursor());
		}
		break;
	case Key::Escape:
		backToMenu();
		break;
	case Key::Character:
		if (key.character == U' ') {
			if (!wasHidden && m_layout) {
				place(m_geometry->cursor());
			}
		}
		else if (key.character == U'n') {
			newGame();
		}
		else if (key.character == U'm') {
			backToMenu();
		}
		else if (key.character == U'q') {
			m_finished = true;
		}
		break;
	case Key::Tab:
	case Key::BackTab:
	case Key::Backspace:
		break;
	}
}

void TuiApp::gameMouse(const MouseEvent& mouse)
{
	if (!m_layout) {
		return;
	}
	const BoardLayout& layout = *m_layout;
	// Into the geometry's square units, see relayout().
	const int x = (mouse.column - layout.column) * layout.cellHeight;
	const int y = (mouse.row - layout.row) * layout.cellWidth;
	if (mouse.action == MouseAction::Move) {
		m_geometry->onMouseMove(x, y);
	}
	else if (mouse.action == MouseAction::Press && mouse.button == MouseButton::Left) {
		m_geometry->onMouseMove(x, y);
		if (const auto cell = m_geometry->hitTest(x, y)) {
			m_cursorVisible = false;
			place(*cell);
		}
	}
}

void TuiApp::drawGame(Screen& screen) const
{
	const Styles styles(m_theme);
	const GameRules& rules = m_model->rules();
	drawCentered(screen, 0,
				 "Tic-Tac-Toe: " + std::to_string(rules.winLength) + " in a row on " + std::to_string(rules.width)
					 + " x " + std::to_string(rules.height),
				 styles.title);

	if (!m_layout) {
		const int needColumns = rules.width * CellSizes.back().width;
		const int needRows = rules.height * CellSizes.back().height + ChromeRows;
		const int middle = m_size.rows / 2;
		drawCentered(screen, middle - 1, "The terminal is too small for the board.", styles.warning);
		drawCentered(screen, middle,
					 "Need " + std::to_string(needColumns) + " x " + std::to_string(needRows) + ", have "
						 + std::to_string(m_size.columns) + " x " + std::to_string(m_size.rows) + ".",
					 styles.plain);
		drawCentered(screen, middle + 1, "Resize it, or press m for the menu.", styles.dim);
		return;
	}

	const BoardLayout& layout = *m_layout;
	const Board& board = m_model->board();
	const Grid& grid = board.grid();
	const std::optional<Move> last = board.lastMove();
	const std::optional<Position> hovered = m_geometry->hovered();
	const Position cursor = m_geometry->cursor();

	for (size_t i = 0; i < grid.cellCount(); i++) {
		const Position position = grid.position(i);
		const CellRect rect = m_geometry->cellRect(position);
		const int column = layout.column + static_cast<int>(std::lround(rect.x / static_cast<float>(layout.cellHeight)));
		const int row = layout.row + static_cast<int>(std::lround(rect.y / static_cast<float>(layout.cellWidth)));
		const bool winning = board.isWinningCell(i);

		Style style;
		if (winning) {
			style.background = m_theme.winBackground;
		}
		else if (hovered == position || (m_cursorVisible && cursor == position)) {
			style.background = m_theme.highlight;
		}
		else {
			style.background = (position.x + position.y) % 2 == 0 ? m_theme.boardDark : m_theme.boardLight;
		}
		screen.fill(column, row, layout.cellWidth, layout.cellHeight, style);

		const Cell cell = board.cellAt(i);
		if (cell == Cell::Empty) {
			continue;
		}
		style.bold = true;
		style.foreground = winning ? m_theme.winMark : cell == HumanCell ? m_theme.human : m_theme.computer;
		const int markColumn = column + (layout.cellWidth - 1) / 2;
		const int markRow = row + (layout.cellHeight - 1) / 2;
		const bool isLast = last && last->position == position;
		if (isLast && layout.cellWidth >= 3) {
			screen.put(markColumn - 1, markRow, U'[', style);
			screen.put(markColumn + 1, markRow, U']', style);
		}
		style.underline = isLast && layout.cellWidth < 3;   // no room for brackets
		screen.put(markColumn, markRow, cell == Cell::Cross ? U'X' : U'O', style);
	}

	// Status and hint right below the board, or at the bottom of a tight terminal.
	std::string status;
	Style statusStyle = styles.plain;
	if (!m_message.empty()) {
		status = m_message;
		statusStyle = styles.warning;
	}
	else {
		switch (board.status()) {
		case GameStatus::InProgress:
			status = "Your move (O).";
			break;
		case GameStatus::Won:
			status = board.winner() == Mark::Naught ? "You won!" : "The computer won.";
			statusStyle = { board.winner() == Mark::Naught ? m_theme.good : m_theme.bad, m_theme.background, true };
			break;
		case GameStatus::Draw:
			status = "A draw: the board is full.";
			statusStyle = styles.warning;
			break;
		}
		if (board.status() != GameStatus::InProgress) {
			status += " Press n for a new game.";
		}
	}
	const int statusRow = std::min(layout.row + grid.height() * layout.cellHeight + 1, m_size.rows - 2);
	drawCentered(screen, statusRow, status, statusStyle);
	drawCentered(screen, statusRow + 1, "Move: arrows/mouse  Place: Enter/click  n new  m menu  q quit", styles.dim);
}

void TuiApp::draw(Screen& screen) const
{
	if (!(screen.size() == m_size)) {
		screen.resize(m_size);
	}
	screen.clear(Styles(m_theme).plain);
	if (m_page == Page::Menu) {
		drawMenu(screen);
	}
	else {
		drawGame(screen);
	}
}
