#include "theme.h"

#include <charconv>

Theme Theme::dark()
{
	return {
		.background = Color::hex(0x1e1f22),
		.text = Color::hex(0xdfe1e5),
		.dim = Color::hex(0x868a91),
		.title = Color::hex(0xffffff),
		.focusBackground = Color::hex(0x3f9f73),
		.focusText = Color::hex(0xffffff),
		.warning = Color::hex(0xf59e0b),
		.good = Color::hex(0x4ade80),
		.bad = Color::hex(0xf87171),
		.boardLight = Color::hex(0x2b2d30),
		.boardDark = Color::hex(0x25272a),
		.highlight = Color::hex(0x355245),
		.winBackground = Color::hex(0x4a3b12),
		.winMark = Color::hex(0xfde68a),
		.human = Color::hex(0xfb923c),
		.computer = Color::hex(0x4ade80),
	};
}

Theme Theme::light()
{
	return {
		.background = Color::hex(0xf4f6f9),
		.text = Color::hex(0x1f2328),
		.dim = Color::hex(0x6b7280),
		.title = Color::hex(0x000000),
		.focusBackground = Color::hex(0x15803d),
		.focusText = Color::hex(0xffffff),
		.warning = Color::hex(0xb45309),
		.good = Color::hex(0x15803d),
		.bad = Color::hex(0xc0392b),
		.boardLight = Color::hex(0xffffff),
		.boardDark = Color::hex(0xeef1f5),
		.highlight = Color::hex(0xd5f0e1),
		.winBackground = Color::hex(0xfef3c7),
		.winMark = Color::hex(0x92400e),
		.human = Color::hex(0xea580c),
		.computer = Color::hex(0x15803d),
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
