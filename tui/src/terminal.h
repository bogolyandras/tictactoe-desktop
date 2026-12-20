#ifndef TERMINAL_H
#define TERMINAL_H

#include <chrono>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

// The seam between the frontend and the operating system. Nothing above this header knows which
// platform it runs on: the real backends live in terminal_win32.cxx and terminal_posix.cxx,
// the tests use FakeTerminal. Only plain types here, no platform headers.

struct Size {
	int columns = 80;
	int rows = 24;

	constexpr bool operator==(const Size&) const = default;
};

enum class Key { Character, Up, Down, Left, Right, Enter, Escape, Tab, BackTab, Backspace };

struct KeyEvent {
	Key key = Key::Character;
	// Key::Character only. Ctrl+letter arrives as the lower case letter with ctrl set.
	char32_t character = 0;
	bool shift = false;
	bool ctrl = false;

	constexpr bool operator==(const KeyEvent&) const = default;
};

enum class MouseButton { None, Left, Middle, Right };
enum class MouseAction { Press, Release, Move, WheelUp, WheelDown };

// Zero based character cell coordinates.
struct MouseEvent {
	int column = 0;
	int row = 0;
	MouseAction action = MouseAction::Move;
	MouseButton button = MouseButton::None;

	constexpr bool operator==(const MouseEvent&) const = default;
};

struct ResizeEvent {
	Size size;

	constexpr bool operator==(const ResizeEvent&) const = default;
};

// The terminal is gone (input closed, hang-up, termination request): the app should finish.
struct ClosedEvent {
	constexpr bool operator==(const ClosedEvent&) const = default;
};

using Event = std::variant<KeyEvent, MouseEvent, ResizeEvent, ClosedEvent>;

class Terminal {
public:
	Terminal() = default;
	Terminal(const Terminal&) = delete;
	Terminal& operator=(const Terminal&) = delete;
	virtual ~Terminal() = default;

	[[nodiscard]] virtual Size size() const = 0;
	// Writes UTF-8 text with VT escape sequences, blocking until all of it is handed over.
	virtual void write(std::string_view text) = 0;
	// The next input event, waiting up to the timeout; nullopt on timeout.
	[[nodiscard]] virtual auto poll(std::chrono::milliseconds timeout) -> std::optional<Event> = 0;
};

// Puts the real terminal into raw mode with VT processing and returns the platform's backend;
// the destructor restores the terminal. Defined in terminal_win32.cxx / terminal_posix.cxx.
// Fails with a message when the standard streams are not a terminal.
[[nodiscard]] auto makeTerminal() -> std::expected<std::unique_ptr<Terminal>, std::string>;

// What the operating system says about light or dark apps, when it says anything: true for light,
// false for dark, empty when unknown (always on POSIX). Used when the terminal does not tell.
[[nodiscard]] auto systemPrefersLight() -> std::optional<bool>;

#endif // TERMINAL_H
