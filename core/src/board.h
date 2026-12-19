#ifndef BOARD_H
#define BOARD_H

#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <vector>

#include "errors.h"
#include "grid.h"
#include "winlines.h"

enum class GameStatus { InProgress, Won, Draw };

struct MoveResult {
	Move move;
	GameStatus status = GameStatus::InProgress;
	// Every cell that is part of a winning row; empty unless status is Won.
	std::vector<Position> winningCells;
};

// The rules authority: cells, move history and result. It knows nothing about the AI,
// the pixel geometry or any presentation state.
class Board {
	std::shared_ptr<const WinLines> m_lines;
	std::vector<Cell> m_cells;
	std::vector<Move> m_history;
	GameStatus m_status = GameStatus::InProgress;
	std::vector<Position> m_winningCells;
	std::vector<bool> m_winningMask;

public:
	explicit Board(std::shared_ptr<const WinLines> lines);

	[[nodiscard]] const Grid& grid() const { return m_lines->grid(); }
	[[nodiscard]] auto cell(Position position) const -> std::expected<Cell, OutOfBounds>;
	// The index must be below grid().cellCount().
	[[nodiscard]] Cell cellAt(const size_t index) const { return m_cells[index]; }

	[[nodiscard]] std::span<const Move> history() const { return m_history; }
	[[nodiscard]] auto lastMove() const -> std::optional<Move>;
	[[nodiscard]] GameStatus status() const { return m_status; }
	[[nodiscard]] auto winner() const -> std::optional<Mark>;
	[[nodiscard]] std::span<const Position> winningCells() const { return m_winningCells; }
	// True for the cells of a winning row. The index must be below grid().cellCount().
	[[nodiscard]] bool isWinningCell(const size_t index) const { return m_winningMask[index]; }

	// The first move may be of either mark, after that the marks alternate.
	[[nodiscard]] auto place(Move move) -> std::expected<MoveResult, MoveError>;
	void reset();
};

#endif // BOARD_H
