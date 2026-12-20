// The Windows console backend. Needs Windows 10 (1809) or later: the console is switched to virtual
// terminal mode both ways, so output is the same escape sequences as on Linux and input arrives as
// the same byte stream (keys as CSI sequences, mouse as SGR reports) for the shared InputParser.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <iterator>
#include <string>

#include "bufferedterminal.h"

// Older SDK / MinGW headers lack some of these.
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#ifndef DISABLE_NEWLINE_AUTO_RETURN
#define DISABLE_NEWLINE_AUTO_RETURN 0x0008
#endif
#ifndef ENABLE_VIRTUAL_TERMINAL_INPUT
#define ENABLE_VIRTUAL_TERMINAL_INPUT 0x0200
#endif

namespace {

// Set by Ctrl+C / Ctrl+Break, which would otherwise kill the process with the console still in
// app mode. The terminal turns it into a ClosedEvent so the app can leave cleanly.
HANDLE g_interrupt = nullptr;

BOOL WINAPI onConsoleControl(const DWORD type)
{
	if (type == CTRL_C_EVENT || type == CTRL_BREAK_EVENT) {
		SetEvent(g_interrupt);
		return TRUE;
	}
	return FALSE;   // closing the window and the like: the default handling
}

std::wstring toWide(const std::string_view utf8)
{
	if (utf8.empty()) {
		return {};
	}
	const int length = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
	std::wstring wide(static_cast<size_t>(length), L'\0');
	MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), wide.data(), length);
	return wide;
}

std::string toUtf8(const std::wstring_view wide)
{
	if (wide.empty()) {
		return {};
	}
	const int length = WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
	std::string utf8(static_cast<size_t>(length), '\0');
	WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), utf8.data(), length, nullptr, nullptr);
	return utf8;
}

class Win32Terminal final : public BufferedTerminal {
	HANDLE m_in;
	HANDLE m_out;
	DWORD m_savedInMode;
	DWORD m_savedOutMode;
	std::wstring m_pendingInput;   // a UTF-16 high surrogate waiting for its low half

	void readInput()
	{
		INPUT_RECORD records[128];
		DWORD count = 0;
		if (!ReadConsoleInputW(m_in, records, static_cast<DWORD>(std::size(records)), &count)) {
			markClosed();
			return;
		}
		std::wstring text = std::move(m_pendingInput);
		m_pendingInput.clear();
		for (DWORD i = 0; i < count; i++) {
			const INPUT_RECORD& record = records[i];
			if (record.EventType == KEY_EVENT) {
				const KEY_EVENT_RECORD& key = record.Event.KeyEvent;
				if (key.bKeyDown && key.uChar.UnicodeChar != 0) {
					text += key.uChar.UnicodeChar;
				}
			}
			else if (record.EventType == WINDOW_BUFFER_SIZE_EVENT) {
				queueEvent(ResizeEvent{ size() });
			}
		}
		if (!text.empty() && IS_HIGH_SURROGATE(text.back())) {
			m_pendingInput.assign(1, text.back());
			text.pop_back();
		}
		if (!text.empty()) {
			feedInput(toUtf8(text));
		}
	}

public:
	Win32Terminal(const HANDLE in, const HANDLE out, const DWORD savedInMode, const DWORD savedOutMode) :
		m_in{ in }, m_out{ out }, m_savedInMode{ savedInMode }, m_savedOutMode{ savedOutMode }
	{}

	~Win32Terminal() override
	{
		SetConsoleCtrlHandler(onConsoleControl, FALSE);
		SetConsoleMode(m_in, m_savedInMode);
		SetConsoleMode(m_out, m_savedOutMode);
		CloseHandle(g_interrupt);
		g_interrupt = nullptr;
	}

	[[nodiscard]] Size size() const override
	{
		CONSOLE_SCREEN_BUFFER_INFO info;
		if (!GetConsoleScreenBufferInfo(m_out, &info)) {
			return {};
		}
		// The visible window, not the scroll-back buffer.
		return { info.srWindow.Right - info.srWindow.Left + 1, info.srWindow.Bottom - info.srWindow.Top + 1 };
	}

	void write(const std::string_view text) override
	{
		const std::wstring wide = toWide(text);
		size_t offset = 0;
		while (offset < wide.size()) {
			size_t count = std::min<size_t>(wide.size() - offset, 8192);
			if (offset + count < wide.size() && IS_HIGH_SURROGATE(wide[offset + count - 1])) {
				count--;   // keep a surrogate pair in one call
			}
			DWORD written = 0;
			if (!WriteConsoleW(m_out, wide.data() + offset, static_cast<DWORD>(count), &written, nullptr) || written == 0) {
				return;   // the console is gone
			}
			offset += written;
		}
	}

protected:
	void waitForInput(const std::chrono::milliseconds timeout) override
	{
		const HANDLE handles[2] = { m_in, g_interrupt };
		const DWORD result = WaitForMultipleObjects(2, handles, FALSE, static_cast<DWORD>(timeout.count()));
		if (result == WAIT_OBJECT_0) {
			readInput();
		}
		else if (result != WAIT_TIMEOUT) {
			markClosed();   // interrupted, or the wait failed
		}
	}
};

}   // namespace

auto makeTerminal() -> std::expected<std::unique_ptr<Terminal>, std::string>
{
	const HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
	const HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD inMode = 0;
	DWORD outMode = 0;
	if (!GetConsoleMode(in, &inMode) || !GetConsoleMode(out, &outMode)) {
		return std::unexpected("standard input and output must be a console, not redirected");
	}

	const DWORD wantedOut = outMode | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING | DISABLE_NEWLINE_AUTO_RETURN;
	if (!SetConsoleMode(out, wantedOut)) {
		return std::unexpected("this console does not support virtual terminal sequences (Windows 10 or later is needed)");
	}
	// No line input, echo, Ctrl+C processing or quick edit (it would swallow the mouse).
	const DWORD wantedIn = ENABLE_EXTENDED_FLAGS | ENABLE_WINDOW_INPUT | ENABLE_MOUSE_INPUT | ENABLE_VIRTUAL_TERMINAL_INPUT;
	if (!SetConsoleMode(in, wantedIn)) {
		SetConsoleMode(out, outMode);
		return std::unexpected("this console does not support virtual terminal input (Windows 10 version 1809 or later is needed)");
	}

	g_interrupt = CreateEventW(nullptr, TRUE, FALSE, nullptr);
	SetConsoleCtrlHandler(onConsoleControl, TRUE);
	return std::make_unique<Win32Terminal>(in, out, inMode, outMode);
}

auto systemPrefersLight() -> std::optional<bool>
{
	DWORD value = 0;
	DWORD size = sizeof(value);
	const LSTATUS status = RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
										L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &value, &size);
	if (status != ERROR_SUCCESS) {
		return std::nullopt;
	}
	return value != 0;
}
