#ifndef GRIDGEOMETRY_H
#define GRIDGEOMETRY_H

#include <optional>

#include "grid.h"

// Where one cell is drawn, relative to the client area.
struct CellRect {
	float x = 0;
	float y = 0;
	float size = 0;   // cells are squares
};

// Pixel geometry of the table in a window, plus the keyboard cursor and the mouse hover.
// It knows nothing about the game.
class GridGeometry {
	Grid m_grid;
	float m_sizeX = 100;
	float m_sizeY = 100;
	float m_cellSize = 10;
	float m_offsetX = 0;
	float m_offsetY = 0;

	Position m_cursor;
	int m_mouseX = -1;
	int m_mouseY = -1;

	void recalculate();

public:
	explicit GridGeometry(Grid grid);

	[[nodiscard]] const Grid& grid() const { return m_grid; }
	void changeSize(float sizeX, float sizeY);

	// The cell must be on the grid.
	[[nodiscard]] CellRect cellRect(Position cell) const;
	// The cell under the given client point, if any.
	[[nodiscard]] auto hitTest(int x, int y) const -> std::optional<Position>;

	[[nodiscard]] Position cursor() const { return m_cursor; }
	// Moves the keyboard cursor, staying on the table.
	void moveCursor(int dx, int dy);

	void onMouseMove(int x, int y);
	[[nodiscard]] auto hovered() const -> std::optional<Position> { return hitTest(m_mouseX, m_mouseY); }
};

#endif // GRIDGEOMETRY_H
