#include "board.h"

#include <algorithm>

Board::Board(std::shared_ptr<const WinLines> lines) :
	m_lines{ std::move(lines) },
	m_cells(m_lines->grid().cellCount(), Cell::Empty),
	m_winningMask(m_lines->grid().cellCount(), false)
{}

auto Board::cell(const Position position) const -> std::expected<Cell, OutOfBounds>
{
	const auto index = grid().index(position);
	if (!index) {
		return std::unexpected(OutOfBounds{});
	}
	return m_cells[*index];
}

auto Board::lastMove() const -> std::optional<Move>
{
	if (m_history.empty()) {
		return std::nullopt;
	}
	return m_history.back();
}

auto Board::winner() const -> std::optional<Mark>
{
	if (m_status != GameStatus::Won) {
		return std::nullopt;
	}
	return m_history.back().mark;
}

auto Board::place(const Move move) -> std::expected<MoveResult, MoveError>
{
	if (m_status != GameStatus::InProgress) {
		return std::unexpected(MoveError::GameOver);
	}
	if (!m_history.empty() && m_history.back().mark == move.mark) {
		return std::unexpected(MoveError::NotYourTurn);
	}
	const auto index = grid().index(move.position);
	if (!index) {
		return std::unexpected(MoveError::OutOfBounds);
	}
	if (m_cells[*index] != Cell::Empty) {
		return std::unexpected(MoveError::CellOccupied);
	}

	const Cell placed = toCell(move.mark);
	m_cells[*index] = placed;
	m_history.push_back(move);

	// Only the rows through the new mark can have been completed by it.
	std::vector<size_t> winningIndexes;
	for (const uint32_t id : m_lines->through(*index)) {
		const Line& line = m_lines->all()[id];
		if (std::ranges::all_of(line, [&](const size_t i) { return m_cells[i] == placed; })) {
			winningIndexes.insert(winningIndexes.end(), line.begin(), line.end());
		}
	}

	MoveResult result{ move, GameStatus::InProgress, {} };
	if (!winningIndexes.empty()) {
		std::ranges::sort(winningIndexes);
		const auto duplicates = std::ranges::unique(winningIndexes);
		winningIndexes.erase(duplicates.begin(), duplicates.end());
		for (const size_t i : winningIndexes) {
			m_winningMask[i] = true;
			result.winningCells.push_back(grid().position(i));
		}
		result.status = GameStatus::Won;
		m_winningCells = result.winningCells;
	}
	else if (m_history.size() == m_cells.size()) {
		result.status = GameStatus::Draw;
	}
	m_status = result.status;
	return result;
}

void Board::reset()
{
	std::ranges::fill(m_cells, Cell::Empty);
	m_history.clear();
	m_winningCells.clear();
	std::ranges::fill(m_winningMask, false);
	m_status = GameStatus::InProgress;
}
