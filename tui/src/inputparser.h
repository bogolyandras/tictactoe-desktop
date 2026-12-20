#ifndef INPUTPARSER_H
#define INPUTPARSER_H

#include <optional>
#include <string>
#include <string_view>

#include "terminal.h"

// Turns the byte stream a terminal sends (UTF-8 text, CSI / SS3 key sequences, SGR mouse reports)
// into events. Shared by both backends: Windows delivers the same stream when VT input is on.
class InputParser {
	std::string m_buffer;

public:
	void feed(std::string_view bytes) { m_buffer.append(bytes); }

	// The next complete event; nullopt when the buffered bytes hold none yet.
	[[nodiscard]] auto next() -> std::optional<Event>;

	// True while bytes of an unfinished sequence wait for the rest. A lone ESC looks exactly like the
	// start of a sequence, so the backend waits a few milliseconds and then calls flush().
	[[nodiscard]] bool hasPartial() const { return !m_buffer.empty(); }

	// Gives up on the unfinished sequence: the leading ESC becomes the Escape key, a broken
	// UTF-8 start is dropped. The remaining bytes stay buffered.
	[[nodiscard]] auto flush() -> std::optional<Event>;
};

#endif // INPUTPARSER_H
