#include "theme.h"

#include <charconv>

Theme Theme::dark()
{
	return {
		.background = Color::hex(0x1a1b26),
		.text = Color::hex(0xc0caf5),
		.dim = Color::hex(0x737aa2),
		.title = Color::hex(0xe6ebff),
		.focusBackground = Color::hex(0x3d59a1),
		.focusText = Color::hex(0xffffff),
		.warning = Color::hex(0xe0af68),
		.good = Color::hex(0x9ece6a),
		.bad = Color::hex(0xf7768e),
		.boardLight = Color::hex(0x2b3048),
		.boardDark = Color::hex(0x1f2335),
		.highlight = Color::hex(0x3d59a1),
		.winBackground = Color::hex(0x2f5d3f),
		.winMark = Color::hex(0xe6ffe9),
		.human = Color::hex(0x7dcfff),
		.computer = Color::hex(0xf7768e),
	};
}

Theme Theme::light()
{
	return {
		.background = Color::hex(0xfafafa),
		.text = Color::hex(0x2e3440),
		.dim = Color::hex(0x7b8394),
		.title = Color::hex(0x111827),
		.focusBackground = Color::hex(0x2f5fb3),
		.focusText = Color::hex(0xffffff),
		.warning = Color::hex(0x9a5b00),
		.good = Color::hex(0x2e7d32),
		.bad = Color::hex(0xc0392b),
		.boardLight = Color::hex(0xe9ecf3),
		.boardDark = Color::hex(0xd6dbe7),
		.highlight = Color::hex(0xa9c1f0),
		.winBackground = Color::hex(0xb7e4c7),
		.winMark = Color::hex(0x1b4332),
		.human = Color::hex(0x1d6fa5),
		.computer = Color::hex(0xc0392b),
	};
}

Theme themeFor(const ThemeChoice choice, const std::string_view colorFgBg)
{
	if (choice == ThemeChoice::Dark) {
		return Theme::dark();
	}
	if (choice == ThemeChoice::Light) {
		return Theme::light();
	}
	// The background is the last field ("0;15", or "15;default;0" with a middle one).
	const size_t semicolon = colorFgBg.rfind(';');
	if (semicolon != std::string_view::npos) {
		const std::string_view field = colorFgBg.substr(semicolon + 1);
		int background = -1;
		const auto parsed = std::from_chars(field.data(), field.data() + field.size(), background);
		if (parsed.ec == std::errc{} && (background == 7 || background == 15)) {
			return Theme::light();
		}
	}
	return Theme::dark();
}
