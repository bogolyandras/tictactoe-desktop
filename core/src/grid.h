#ifndef GRID_H
#define GRID_H

#include <compare>
#include <cstddef>
#include <optional>
#include <stdexcept>

struct Position {
	int x = 0;
	int y = 0;

	constexpr auto operator<=>(const Position&) const = default;
};

enum class Mark { Cross, Naught };

enum class Cell { Empty, Cross, Naught };

constexpr Mark opposite(const Mark mark)
{
	return mark == Mark::Cross ? Mark::Naught : Mark::Cross;
}

constexpr Cell toCell(const Mark mark)
{
	return mark == Mark::Cross ? Cell::Cross : Cell::Naught;
}

// The one piece of information that flows between the layers (board, AI, UI).
struct Move {
	Position position;
	Mark mark = Mark::Cross;

	constexpr auto operator<=>(const Move&) const = default;
};

// Dimensions and row-major indexing of a rectangular table. Cheap to copy.
class Grid {
	int m_width;
	int m_height;

public:
	Grid(const int width, const int height) : m_width{ width }, m_height{ height }
	{
		if (width < 1 || height < 1) {
			throw std::invalid_argument("a grid needs at least one column and one row");
		}
	}

	[[nodiscard]] constexpr int width() const { return m_width; }
	[[nodiscard]] constexpr int height() const { return m_height; }
	[[nodiscard]] constexpr size_t cellCount() const { return static_cast<size_t>(m_width) * m_height; }

	[[nodiscard]] constexpr bool contains(const Position p) const
	{
		return p.x >= 0 && p.y >= 0 && p.x < m_width && p.y < m_height;
	}

	[[nodiscard]] constexpr auto index(const Position p) const -> std::optional<size_t>
	{
		if (!contains(p)) {
			return std::nullopt;
		}
		return static_cast<size_t>(p.y) * m_width + p.x;
	}

	// The index must be below cellCount().
	[[nodiscard]] constexpr Position position(const size_t index) const
	{
		return { static_cast<int>(index % m_width), static_cast<int>(index / m_width) };
	}

	constexpr bool operator==(const Grid&) const = default;
};

#endif // GRID_H
