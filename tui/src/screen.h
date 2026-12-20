#ifndef SCREEN_H
#define SCREEN_H

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "terminal.h"

// A color: the terminal's own default, or a fixed RGB value. Fixed values are what make the look
// independent of the terminal's palette.
struct Color {
	std::uint32_t value = 0;   // 0 is the default; otherwise 0x1000000 | 0xRRGGBB

	[[nodiscard]] static constexpr Color hex(const std::uint32_t rgb) { return { 0x1000000u | (rgb & 0xffffffu) }; }
	[[nodiscard]] static constexpr Color rgb(const int r, const int g, const int b)
	{
		return hex((static_cast<std::uint32_t>(r) << 16) | (static_cast<std::uint32_t>(g) << 8) | static_cast<std::uint32_t>(b));
	}
	[[nodiscard]] constexpr bool isDefault() const { return value == 0; }

	constexpr bool operator==(const Color&) const = default;
};

// How many colors the terminal can show: Palette256 maps every color to the nearest of the xterm
// 256 (macOS Terminal.app has no true color).
enum class ColorDepth { TrueColor, Palette256 };

struct Style {
	Color foreground;
	Color background;
	bool bold = false;
	bool underline = false;

	constexpr bool operator==(const Style&) const = default;
};

// One character cell. Every character is assumed to be one column wide (ASCII, box drawing,
// Latin and the like; no CJK or emoji).
struct ScreenCell {
	char32_t character = U' ';
	Style style;

	constexpr bool operator==(const ScreenCell&) const = default;
};

// A frame: a grid of styled characters. Drawing clips at the edges, so callers never check bounds.
class Screen {
	Size m_size;
	std::vector<ScreenCell> m_cells;

public:
	explicit Screen(Size size = {});

	[[nodiscard]] Size size() const { return m_size; }
	// Changes the size; the content is cleared.
	void resize(Size size);
	void clear(Style style = {});

	[[nodiscard]] const ScreenCell& at(int column, int row) const;
	void put(int column, int row, char32_t character, Style style);
	// UTF-8 text, left to right from the given cell; the part outside of the screen is cut off.
	void text(int column, int row, std::string_view utf8, Style style);
	void fill(int column, int row, int width, int height, Style style);

	// The characters only, one string per row, without trailing spaces. For tests and debugging.
	[[nodiscard]] std::vector<std::string> plainRows() const;
};

// Turns frames into the escape sequences that bring the terminal from the previous frame to the
// next one, writing only the cells that changed.
class Presenter {
	ColorDepth m_depth;
	Screen m_shown;
	bool m_valid = false;

public:
	explicit Presenter(const ColorDepth depth = ColorDepth::TrueColor) : m_depth{ depth } {}

	// The next present() repaints everything (after a resize, or when the terminal may have
	// been scribbled on).
	void invalidate() { m_valid = false; }
	[[nodiscard]] std::string present(const Screen& next);
};

// UTF-8 conversion helpers shared with the fake terminal.
void appendUtf8(std::string& out, char32_t codePoint);
[[nodiscard]] std::u32string decodeUtf8(std::string_view utf8);

#endif // SCREEN_H
