#include "gridgeometry.h"

#include <algorithm>

GridGeometry::GridGeometry(const Grid grid) :
	m_grid{ grid },
	m_cursor{ grid.width() / 2, grid.height() / 2 }
{
	recalculate();
}

void GridGeometry::changeSize(const float sizeX, const float sizeY)
{
	m_sizeX = sizeX;
	m_sizeY = sizeY;
	recalculate();
}

void GridGeometry::recalculate()
{
	// The table is centered; cells are the biggest squares that fit.
	m_cellSize = std::min(m_sizeX / static_cast<float>(m_grid.width()), m_sizeY / static_cast<float>(m_grid.height()));
	m_offsetX = (m_sizeX - m_cellSize * static_cast<float>(m_grid.width())) / 2;
	m_offsetY = (m_sizeY - m_cellSize * static_cast<float>(m_grid.height())) / 2;
}

CellRect GridGeometry::cellRect(const Position cell) const
{
	return {
		static_cast<float>(cell.x) * m_cellSize + m_offsetX,
		static_cast<float>(cell.y) * m_cellSize + m_offsetY,
		m_cellSize
	};
}

auto GridGeometry::hitTest(const int x, const int y) const -> std::optional<Position>
{
	if (m_cellSize <= 0) {
		return std::nullopt;
	}
	const float fx = (static_cast<float>(x) - m_offsetX) / m_cellSize;
	const float fy = (static_cast<float>(y) - m_offsetY) / m_cellSize;
	if (fx < 0 || fy < 0) {
		return std::nullopt;
	}
	const Position p{ static_cast<int>(fx), static_cast<int>(fy) };
	if (!m_grid.contains(p)) {
		return std::nullopt;
	}
	return p;
}

void GridGeometry::moveCursor(const int dx, const int dy)
{
	m_cursor.x = std::clamp(m_cursor.x + dx, 0, m_grid.width() - 1);
	m_cursor.y = std::clamp(m_cursor.y + dy, 0, m_grid.height() - 1);
}

void GridGeometry::onMouseMove(const int x, const int y)
{
	m_mouseX = x;
	m_mouseY = y;
}
