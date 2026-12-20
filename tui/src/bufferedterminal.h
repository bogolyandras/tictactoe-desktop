#ifndef BUFFEREDTERMINAL_H
#define BUFFEREDTERMINAL_H

#include <chrono>
#include <deque>

#include "inputparser.h"
#include "terminal.h"

// The part of a real terminal that is the same on every platform: poll() on top of a backend that
// can only wait for input. The backend feeds raw bytes to the parser (feedInput), queues the events
// that do not come from the byte stream (resizes), and flags a closed terminal.
class BufferedTerminal : public Terminal {
	InputParser m_parser;
	std::deque<Event> m_queue;
	bool m_closed = false;
	std::chrono::steady_clock::time_point m_lastInput = std::chrono::steady_clock::now();

protected:
	// Waits up to the timeout for input and hands whatever arrived to feedInput / queueEvent /
	// markClosed. A zero timeout only checks.
	virtual void waitForInput(std::chrono::milliseconds timeout) = 0;

	void feedInput(std::string_view bytes);
	void queueEvent(Event event) { m_queue.push_back(event); }
	void markClosed() { m_closed = true; }

public:
	// How long a lone ESC waits for the rest of a sequence before it counts as the Escape key.
	static constexpr std::chrono::milliseconds EscapeTimeout{ 25 };

	[[nodiscard]] auto poll(std::chrono::milliseconds timeout) -> std::optional<Event> final;
};

#endif // BUFFEREDTERMINAL_H
