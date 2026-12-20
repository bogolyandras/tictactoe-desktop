#ifndef FAKETERMINAL_H
#define FAKETERMINAL_H

#include <deque>
#include <string>
#include <vector>

#include "screen.h"
#include "terminal.h"

// A Terminal for tests: input is a script of events, output is recorded and also interpreted like a
// real terminal would (cursor moves, colors, clear), so a test can look at what the user would see.
// When the script runs out the terminal reports ClosedEvent, which ends the app.
class FakeTerminal final : public Terminal {
	Size m_size;
	std::deque<Event> m_script;
	std::string m_output;
	Screen m_screen;   // what the interpreted output looks like
	Style m_style;
	int m_column = 0;
	int m_row = 0;

	void csi(const std::string& params, const char final)
	{
		if (!params.empty() && params.front() == '?') {
			return;   // private modes: alternate screen, mouse, cursor visibility
		}
		std::vector<int> values;
		size_t start = 0;
		while (start <= params.size()) {
			size_t end = params.find(';', start);
			if (end == std::string::npos) {
				end = params.size();
			}
			values.push_back(end > start ? std::stoi(params.substr(start, end - start)) : 0);
			start = end + 1;
		}
		switch (final) {
		case 'H':
			m_row = (values.size() > 0 && values[0] > 0 ? values[0] : 1) - 1;
			m_column = (values.size() > 1 && values[1] > 0 ? values[1] : 1) - 1;
			break;
		case 'J':
			if (values[0] == 2) {
				m_screen.clear();
			}
			break;
		case 'm':
			for (size_t k = 0; k < values.size(); k++) {
				const int code = values[k];
				if (code == 0) {
					m_style = {};
				}
				else if (code == 1) {
					m_style.bold = true;
				}
				else if (code == 4) {
					m_style.underline = true;
				}
				else if ((code == 38 || code == 48) && k + 4 < values.size() && values[k + 1] == 2) {
					(code == 38 ? m_style.foreground : m_style.background) = Color::rgb(values[k + 2], values[k + 3], values[k + 4]);
					k += 4;
				}
				else if ((code == 38 || code == 48) && k + 2 < values.size() && values[k + 1] == 5) {
					// A palette index, kept as is (not an RGB value) so a test can tell which one it was.
					(code == 38 ? m_style.foreground : m_style.background) = Color{ 0x2000000u | static_cast<std::uint32_t>(values[k + 2]) };
					k += 2;
				}
				else if (code == 39) {
					m_style.foreground = {};
				}
				else if (code == 49) {
					m_style.background = {};
				}
			}
			break;
		default:
			break;
		}
	}

	void interpret(const std::string_view text)
	{
		const std::u32string chars = decodeUtf8(text);
		size_t i = 0;
		while (i < chars.size()) {
			if (chars[i] == 0x1b) {
				if (i + 1 < chars.size() && chars[i + 1] == U'[') {
					size_t j = i + 2;
					std::string params;
					while (j < chars.size() && chars[j] >= 0x20 && chars[j] <= 0x3f) {
						params += static_cast<char>(chars[j++]);
					}
					if (j >= chars.size()) {
						return;   // truncated
					}
					csi(params, static_cast<char>(chars[j]));
					i = j + 1;
					continue;
				}
				i++;
				continue;
			}
			if (chars[i] >= 0x20) {
				m_screen.put(m_column++, m_row, chars[i], m_style);   // no auto-wrap, like the real thing
			}
			i++;
		}
	}

public:
	explicit FakeTerminal(const Size size = { 100, 40 }) :
		m_size{ size }, m_screen{ size }
	{}

	// ---- scripting the input
	void push(const Event& event) { m_script.push_back(event); }
	void pushKey(const Key key, const bool shift = false)
	{
		KeyEvent event;
		event.key = key;
		event.shift = shift;
		push(event);
	}
	void pushChar(const char32_t character)
	{
		KeyEvent event;
		event.character = character;
		push(event);
	}
	void pushMouse(const MouseAction action, const int column, const int row, const MouseButton button = MouseButton::Left)
	{
		push(MouseEvent{ column, row, action, button });
	}
	void pushResize(const Size size) { push(ResizeEvent{ size }); }

	// ---- looking at the output
	[[nodiscard]] const std::string& output() const { return m_output; }
	void clearOutput() { m_output.clear(); }
	[[nodiscard]] const Screen& screen() const { return m_screen; }
	[[nodiscard]] std::vector<std::string> rows() const { return m_screen.plainRows(); }

	// ---- Terminal
	[[nodiscard]] Size size() const override { return m_size; }

	void write(const std::string_view text) override
	{
		m_output += text;
		interpret(text);
	}

	[[nodiscard]] auto poll(std::chrono::milliseconds) -> std::optional<Event> override
	{
		if (m_script.empty()) {
			return ClosedEvent{};
		}
		const Event event = m_script.front();
		m_script.pop_front();
		if (const auto* resize = std::get_if<ResizeEvent>(&event)) {
			m_size = resize->size;
			m_screen.resize(m_size);   // a real terminal's content is not to be trusted after a resize
		}
		return event;
	}
};

#endif // FAKETERMINAL_H
