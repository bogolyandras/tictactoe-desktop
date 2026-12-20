#include "screen.h"

#include <algorithm>
#include <array>
#include <cstdlib>

void appendUtf8(std::string& out, const char32_t codePoint)
{
	if (codePoint < 0x80) {
		out += static_cast<char>(codePoint);
	}
	else if (codePoint < 0x800) {
		out += static_cast<char>(0xc0 | (codePoint >> 6));
		out += static_cast<char>(0x80 | (codePoint & 0x3f));
	}
	else if (codePoint < 0x10000) {
		out += static_cast<char>(0xe0 | (codePoint >> 12));
		out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3f));
		out += static_cast<char>(0x80 | (codePoint & 0x3f));
	}
	else {
		out += static_cast<char>(0xf0 | (codePoint >> 18));
		out += static_cast<char>(0x80 | ((codePoint >> 12) & 0x3f));
		out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3f));
		out += static_cast<char>(0x80 | (codePoint & 0x3f));
	}
}

std::u32string decodeUtf8(const std::string_view utf8)
{
	std::u32string result;
	size_t i = 0;
	while (i < utf8.size()) {
		const auto lead = static_cast<unsigned char>(utf8[i]);
		size_t length = 1;
		char32_t codePoint = lead;
		if (lead >= 0xf0) {
			length = 4;
			codePoint = lead & 0x07u;
		}
		else if (lead >= 0xe0) {
			length = 3;
			codePoint = lead & 0x0fu;
		}
		else if (lead >= 0xc0) {
			length = 2;
			codePoint = lead & 0x1fu;
		}
		if (i + length > utf8.size()) {
			break;   // truncated at the end: drop it
		}
		for (size_t k = 1; k < length; k++) {
			codePoint = (codePoint << 6) | (static_cast<unsigned char>(utf8[i + k]) & 0x3fu);
		}
		result += codePoint;
		i += length;
	}
	return result;
}

Screen::Screen(const Size size)
{
	resize(size);
}

void Screen::resize(const Size size)
{
	m_size = { std::max(0, size.columns), std::max(0, size.rows) };
	m_cells.assign(static_cast<size_t>(m_size.columns) * m_size.rows, ScreenCell{});
}

void Screen::clear(const Style style)
{
	std::ranges::fill(m_cells, ScreenCell{ U' ', style });
}

const ScreenCell& Screen::at(const int column, const int row) const
{
	return m_cells[static_cast<size_t>(row) * m_size.columns + column];
}

void Screen::put(const int column, const int row, const char32_t character, const Style style)
{
	if (column < 0 || row < 0 || column >= m_size.columns || row >= m_size.rows) {
		return;
	}
	m_cells[static_cast<size_t>(row) * m_size.columns + column] = { character, style };
}

void Screen::text(const int column, const int row, const std::string_view utf8, const Style style)
{
	int x = column;
	for (const char32_t character : decodeUtf8(utf8)) {
		put(x++, row, character, style);
	}
}

void Screen::fill(const int column, const int row, const int width, const int height, const Style style)
{
	for (int y = row; y < row + height; y++) {
		for (int x = column; x < column + width; x++) {
			put(x, y, U' ', style);
		}
	}
}

std::vector<std::string> Screen::plainRows() const
{
	std::vector<std::string> rows;
	for (int y = 0; y < m_size.rows; y++) {
		std::string line;
		for (int x = 0; x < m_size.columns; x++) {
			appendUtf8(line, at(x, y).character);
		}
		while (line.ends_with(' ')) {
			line.pop_back();
		}
		rows.push_back(std::move(line));
	}
	return rows;
}

namespace {

// Nearest xterm-256 index: the 6x6x6 color cube (16..231) or the grey ramp (232..255).
int paletteIndex(const int r, const int g, const int b)
{
	constexpr std::array<int, 6> Levels{ 0, 95, 135, 175, 215, 255 };
	const auto nearestLevel = [&](const int v) {
		int best = 0;
		for (int i = 1; i < 6; i++) {
			if (std::abs(Levels[i] - v) < std::abs(Levels[best] - v)) {
				best = i;
			}
		}
		return best;
	};
	const int ri = nearestLevel(r);
	const int gi = nearestLevel(g);
	const int bi = nearestLevel(b);
	const int cubeError = (Levels[ri] - r) * (Levels[ri] - r) + (Levels[gi] - g) * (Levels[gi] - g) + (Levels[bi] - b) * (Levels[bi] - b);

	const int grey = std::clamp((r + g + b) / 3, 8, 238);
	const int greyStep = (grey - 8 + 5) / 10;   // 0..23, level 8 + 10 * step
	const int greyLevel = 8 + 10 * greyStep;
	const int greyError = (greyLevel - r) * (greyLevel - r) + (greyLevel - g) * (greyLevel - g) + (greyLevel - b) * (greyLevel - b);
	return greyError < cubeError ? 232 + greyStep : 16 + 36 * ri + 6 * gi + bi;
}

// The SGR parameters selecting a color; `base` is 38 for a foreground and 48 for a background.
void appendColor(std::string& out, const int base, const Color color, const ColorDepth depth)
{
	const int r = static_cast<int>((color.value >> 16) & 0xff);
	const int g = static_cast<int>((color.value >> 8) & 0xff);
	const int b = static_cast<int>(color.value & 0xff);
	out += ';' + std::to_string(base);
	if (depth == ColorDepth::TrueColor) {
		out += ";2;" + std::to_string(r) + ';' + std::to_string(g) + ';' + std::to_string(b);
	}
	else {
		out += ";5;" + std::to_string(paletteIndex(r, g, b));
	}
}

void appendStyle(std::string& out, const Style& style, const ColorDepth depth)
{
	out += "\x1b[0";
	if (style.bold) {
		out += ";1";
	}
	if (style.underline) {
		out += ";4";
	}
	if (!style.foreground.isDefault()) {
		appendColor(out, 38, style.foreground, depth);
	}
	if (!style.background.isDefault()) {
		appendColor(out, 48, style.background, depth);
	}
	out += 'm';
}

void appendCursorTo(std::string& out, const int column, const int row)
{
	out += "\x1b[" + std::to_string(row + 1) + ';' + std::to_string(column + 1) + 'H';
}

}   // namespace

std::string Presenter::present(const Screen& next)
{
	const Size size = next.size();
	std::string out;
	if (size.columns == 0 || size.rows == 0) {
		m_valid = false;
		return out;
	}

	const bool everything = !m_valid || !(m_shown.size() == size);

	Style current;
	int cursorColumn = -1;   // where the terminal's cursor is; -1 when unknown
	int cursorRow = -1;
	for (int row = 0; row < size.rows; row++) {
		for (int column = 0; column < size.columns; column++) {
			const ScreenCell& cell = next.at(column, row);
			if (!everything && cell == m_shown.at(column, row)) {
				continue;
			}
			if (everything && cell == ScreenCell{}) {
				continue;   // the clear already made it a blank default cell
			}
			if (cursorRow != row || cursorColumn != column) {
				appendCursorTo(out, column, row);
			}
			if (!(cell.style == current)) {
				appendStyle(out, cell.style, m_depth);
				current = cell.style;
			}
			appendUtf8(out, cell.character);
			cursorRow = row;
			cursorColumn = column + 1;
			if (cursorColumn >= size.columns) {
				cursorColumn = -1;   // the cursor waits at the last column: its position is not column + 1
			}
		}
	}
	if (!(current == Style{})) {
		out += "\x1b[0m";
	}

	m_shown = next;
	m_valid = true;
	if (!everything && out.empty()) {
		return out;   // nothing changed
	}
	// The cells above assume the terminal starts from the default style.
	return std::string("\x1b[0m") + (everything ? "\x1b[2J" : "") + out;
}
