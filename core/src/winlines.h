#ifndef WINLINES_H
#define WINLINES_H

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "grid.h"

// Number of marks in a row needed to win.
inline constexpr int WinLength = 5;

// The cell indexes (see Grid::index) of one possible winning row.
using Line = std::array<size_t, WinLength>;

// All possible winning rows of a grid. Depends only on the dimensions, so it is built
// once and shared (immutable) between the board and the AIs.
class WinLines {
	Grid m_grid;
	std::vector<Line> m_lines;
	std::vector<std::vector<uint32_t>> m_through;

public:
	explicit WinLines(Grid grid);

	[[nodiscard]] const Grid& grid() const { return m_grid; }
	[[nodiscard]] std::span<const Line> all() const { return m_lines; }
	// Ids (indexes into all()) of the lines going through the cell. The cell index must be valid.
	[[nodiscard]] std::span<const uint32_t> through(const size_t cellIndex) const { return m_through[cellIndex]; }
};

#endif // WINLINES_H
