#include "bufferedterminal.h"

#include <algorithm>

void BufferedTerminal::feedInput(const std::string_view bytes)
{
	m_parser.feed(bytes);
	m_lastInput = std::chrono::steady_clock::now();
}

auto BufferedTerminal::poll(const std::chrono::milliseconds timeout) -> std::optional<Event>
{
	using Clock = std::chrono::steady_clock;
	using namespace std::chrono_literals;

	const auto deadline = Clock::now() + timeout;
	bool waited = false;   // even a zero timeout looks at the terminal once
	for (;;) {
		if (!m_queue.empty()) {
			Event event = m_queue.front();
			m_queue.pop_front();
			return event;
		}
		if (auto event = m_parser.next()) {
			return event;
		}
		if (m_closed) {
			return ClosedEvent{};
		}

		const auto now = Clock::now();
		auto wait = deadline > now ? std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now) : 0ms;
		if (m_parser.hasPartial()) {
			// Half a sequence: more is probably on its way, unless it is a lone ESC key press.
			const auto age = now - m_lastInput;
			if (age >= EscapeTimeout) {
				if (auto event = m_parser.flush()) {
					return event;
				}
				continue;
			}
			wait = std::min(wait, std::chrono::duration_cast<std::chrono::milliseconds>(EscapeTimeout - age) + 1ms);
		}
		if (waited && now >= deadline) {
			return std::nullopt;
		}
		waitForInput(wait);
		waited = true;
	}
}
