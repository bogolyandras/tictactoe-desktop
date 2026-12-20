#include "winlines.h"

#include <stdexcept>

WinLines::WinLines(const Grid grid, const int winLength) :
	m_grid{ grid },
	m_winLength{ winLength },
	m_through(grid.cellCount())
{
	if (winLength < MinWinLength || winLength > MaxWinLength) {
		throw std::invalid_argument("unsupported winning row length");
	}

	// right, down, down-right, down-left
	static constexpr Position directions[] = { { 1, 0 }, { 0, 1 }, { 1, 1 }, { -1, 1 } };

	for (int y = 0; y < grid.height(); y++) {
		for (int x = 0; x < grid.width(); x++) {
			for (const Position d : directions) {
				const Position end{ x + (winLength - 1) * d.x, y + (winLength - 1) * d.y };
				if (!grid.contains(end)) {
					continue;
				}
				const auto id = static_cast<uint32_t>(m_cells.size() / winLength);
				for (int k = 0; k < winLength; k++) {
					const size_t cell = *grid.index({ x + k * d.x, y + k * d.y });
					m_cells.push_back(cell);
					m_through[cell].push_back(id);
				}
			}
		}
	}
}
