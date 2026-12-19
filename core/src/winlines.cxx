#include "winlines.h"

WinLines::WinLines(const Grid grid) :
	m_grid{ grid },
	m_through(grid.cellCount())
{
	// right, down, down-right, down-left
	static constexpr Position directions[] = { { 1, 0 }, { 0, 1 }, { 1, 1 }, { -1, 1 } };

	for (int y = 0; y < grid.height(); y++) {
		for (int x = 0; x < grid.width(); x++) {
			for (const Position d : directions) {
				const Position end{ x + (WinLength - 1) * d.x, y + (WinLength - 1) * d.y };
				if (!grid.contains(end)) {
					continue;
				}
				Line line;
				for (int k = 0; k < WinLength; k++) {
					line[k] = *grid.index({ x + k * d.x, y + k * d.y });
				}
				const auto id = static_cast<uint32_t>(m_lines.size());
				m_lines.push_back(line);
				for (const size_t cell : line) {
					m_through[cell].push_back(id);
				}
			}
		}
	}
}
