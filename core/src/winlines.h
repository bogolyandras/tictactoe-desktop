#ifndef WINLINES_H
#define WINLINES_H

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "gamerules.h"
#include "grid.h"

// The cell indexes (see Grid::index) of one possible winning row; winLength() long.
using Line = std::span<const size_t>;

// All possible winning rows of a grid. Depends only on the dimensions and the winning
// length, so it is built once and shared (immutable) between the board and the AIs.
class WinLines {
	Grid m_grid;
	int m_winLength;
	std::vector<size_t> m_cells;   // all rows back to back, m_winLength cells each
	std::vector<std::vector<uint32_t>> m_through;

public:
	// Throws std::invalid_argument if winLength is outside MinWinLength..MaxWinLength.
	WinLines(Grid grid, int winLength);

	[[nodiscard]] const Grid& grid() const { return m_grid; }
	// Number of marks in a row needed to win.
	[[nodiscard]] int winLength() const { return m_winLength; }
	[[nodiscard]] size_t lineCount() const { return m_cells.size() / m_winLength; }
	// The line with the given id (below lineCount()).
	[[nodiscard]] Line line(const size_t id) const
	{
		return Line(m_cells).subspan(id * m_winLength, m_winLength);
	}
	// Ids of the lines going through the cell. The cell index must be valid.
	[[nodiscard]] std::span<const uint32_t> through(const size_t cellIndex) const { return m_through[cellIndex]; }
};

#endif // WINLINES_H
