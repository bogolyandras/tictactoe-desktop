#include "inputparser.h"

#include <algorithm>
#include <charconv>
#include <vector>

namespace {

// Sequences longer than this are garbage; they are dropped instead of waiting for an end.
constexpr size_t MaxSequenceLength = 64;

// What one parsing step consumed. A length of 0 means "incomplete: wait for more bytes";
// an empty event means "consumed and ignored".
struct Parsed {
	size_t length = 0;
	std::optional<Event> event;
};

Event keyEvent(const Key key)
{
	KeyEvent event;
	event.key = key;
	return event;
}

Event characterEvent(const char32_t character, const bool ctrl = false)
{
	KeyEvent event;
	event.key = Key::Character;
	event.character = character;
	event.ctrl = ctrl;
	return event;
}

// "1;5" gives {1, 5}; an empty or malformed field is 0.
std::vector<int> parseParams(const std::string_view text)
{
	std::vector<int> values;
	size_t start = 0;
	while (start <= text.size()) {
		size_t end = text.find(';', start);
		if (end == std::string_view::npos) {
			end = text.size();
		}
		int value = 0;
		const std::string_view field = text.substr(start, end - start);
		std::from_chars(field.data(), field.data() + field.size(), value);   // leaves 0 on failure
		values.push_back(value);
		start = end + 1;
	}
	return values;
}

// The arrow behind a CSI / SS3 final byte, with the modifiers of an "1;<m>" parameter list.
std::optional<Event> arrowEvent(const char final, const std::vector<int>& params)
{
	Key key;
	switch (final) {
	case 'A': key = Key::Up; break;
	case 'B': key = Key::Down; break;
	case 'C': key = Key::Right; break;
	case 'D': key = Key::Left; break;
	default: return std::nullopt;
	}
	KeyEvent event;
	event.key = key;
	if (params.size() >= 2 && params[1] >= 1) {
		const int modifiers = params[1] - 1;   // 1 shift, 2 alt, 4 ctrl
		event.shift = (modifiers & 1) != 0;
		event.ctrl = (modifiers & 4) != 0;
	}
	return event;
}

// "<b;x;y" with final M (press, motion) or m (release): the SGR mouse report.
std::optional<Event> mouseEvent(const std::string_view params, const char final)
{
	const std::vector<int> values = parseParams(params.substr(1));
	if (values.size() < 3) {
		return std::nullopt;
	}
	const int code = values[0];
	MouseEvent event;
	event.column = std::max(0, values[1] - 1);
	event.row = std::max(0, values[2] - 1);
	switch (code & 3) {
	case 0: event.button = MouseButton::Left; break;
	case 1: event.button = MouseButton::Middle; break;
	case 2: event.button = MouseButton::Right; break;
	default: event.button = MouseButton::None; break;
	}
	if ((code & 64) != 0) {
		event.action = (code & 1) != 0 ? MouseAction::WheelDown : MouseAction::WheelUp;
		event.button = MouseButton::None;
	}
	else if ((code & 32) != 0) {
		event.action = MouseAction::Move;
	}
	else {
		event.action = final == 'M' ? MouseAction::Press : MouseAction::Release;
	}
	return event;
}

// buf starts with ESC [
Parsed parseCsi(const std::string_view buf)
{
	// The legacy X10 mouse report, ESC [ M followed by three raw bytes: only seen when a terminal
	// ignores the SGR mode. Skipped whole so its bytes do not turn into key presses.
	if (buf.size() >= 3 && buf[2] == 'M') {
		return buf.size() >= 6 ? Parsed{ 6, std::nullopt } : Parsed{};
	}
	size_t i = 2;
	while (i < buf.size() && buf[i] >= 0x20 && buf[i] <= 0x3f) {   // parameter and intermediate bytes
		i++;
	}
	if (i >= buf.size()) {
		return buf.size() > MaxSequenceLength ? Parsed{ buf.size(), std::nullopt } : Parsed{};
	}
	const char final = buf[i];
	const size_t length = i + 1;
	if (static_cast<unsigned char>(final) < 0x40 || static_cast<unsigned char>(final) > 0x7e) {
		return { length, std::nullopt };   // malformed: drop it
	}
	const std::string_view params = buf.substr(2, i - 2);
	if (params.starts_with('<') && (final == 'M' || final == 'm')) {
		return { length, mouseEvent(params, final) };
	}
	if (final == 'Z') {
		return { length, keyEvent(Key::BackTab) };
	}
	return { length, arrowEvent(final, parseParams(params)) };   // anything else is ignored
}

Parsed parseOne(const std::string_view buf)
{
	const auto c = static_cast<unsigned char>(buf[0]);

	if (c == 0x1b) {
		if (buf.size() < 2) {
			return {};
		}
		if (buf[1] == '[') {
			return parseCsi(buf);
		}
		if (buf[1] == 'O') {   // SS3: arrows in application cursor mode, F1..F4
			if (buf.size() < 3) {
				return {};
			}
			return { 3, arrowEvent(buf[2], {}) };
		}
		return { 1, keyEvent(Key::Escape) };   // ESC then something else (Alt+key): the ESC stands alone
	}
	if (c == '\r' || c == '\n') {
		return { 1, keyEvent(Key::Enter) };
	}
	if (c == '\t') {
		return { 1, keyEvent(Key::Tab) };
	}
	if (c == 0x08 || c == 0x7f) {
		return { 1, keyEvent(Key::Backspace) };
	}
	if (c < 0x20) {
		if (c == 0 || c > 26) {
			return { 1, std::nullopt };
		}
		return { 1, characterEvent(static_cast<char32_t>('a' + c - 1), true) };   // Ctrl+A..Z
	}
	if (c < 0x80) {
		return { 1, characterEvent(c) };
	}

	// UTF-8
	size_t length = 0;
	if (c >= 0xc2 && c <= 0xdf) {
		length = 2;
	}
	else if ((c & 0xf0) == 0xe0) {
		length = 3;
	}
	else if (c >= 0xf0 && c <= 0xf4) {
		length = 4;
	}
	if (length == 0) {
		return { 1, std::nullopt };   // a stray continuation byte or an invalid lead
	}
	for (size_t k = 1; k < std::min(length, buf.size()); k++) {
		if ((static_cast<unsigned char>(buf[k]) & 0xc0) != 0x80) {
			return { 1, std::nullopt };   // broken sequence: drop the lead byte
		}
	}
	if (buf.size() < length) {
		return {};
	}
	char32_t codePoint = c & (0xffu >> (length + 1));
	for (size_t k = 1; k < length; k++) {
		codePoint = (codePoint << 6) | (static_cast<unsigned char>(buf[k]) & 0x3f);
	}
	return { length, characterEvent(codePoint) };
}

}   // namespace

auto InputParser::next() -> std::optional<Event>
{
	while (!m_buffer.empty()) {
		Parsed parsed = parseOne(m_buffer);
		if (parsed.length == 0) {
			return std::nullopt;
		}
		m_buffer.erase(0, parsed.length);
		if (parsed.event) {
			return parsed.event;
		}
	}
	return std::nullopt;
}

auto InputParser::flush() -> std::optional<Event>
{
	if (m_buffer.empty()) {
		return std::nullopt;
	}
	const char first = m_buffer.front();
	m_buffer.erase(0, 1);
	if (first == '\x1b') {
		return keyEvent(Key::Escape);
	}
	return std::nullopt;
}
