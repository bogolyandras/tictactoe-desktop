// The POSIX terminal backend (Linux, macOS, BSDs): termios raw mode, poll(2) on the input and on a
// self-pipe that the signal handlers write to, so a resize or a termination request wakes poll().
#include <cerrno>
#include <csignal>
#include <cstring>

#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#include "bufferedterminal.h"

namespace {

// The write end of the self-pipe, for the signal handler. 'w' means resized, 't' terminate.
int g_signalPipeWrite = -1;

void onSignal(const int signal)
{
	const int savedErrno = errno;
	const char code = signal == SIGWINCH ? 'w' : 't';
	if (g_signalPipeWrite >= 0) {
		[[maybe_unused]] const ssize_t ignored = ::write(g_signalPipeWrite, &code, 1);
	}
	errno = savedErrno;
}

class PosixTerminal final : public BufferedTerminal {
	termios m_savedTermios;
	int m_signalPipe[2];
	struct sigaction m_savedWinch;
	struct sigaction m_savedTerm;
	struct sigaction m_savedHup;
	struct sigaction m_savedInt;

	void handleSignals()
	{
		char codes[16];
		const ssize_t count = ::read(m_signalPipe[0], codes, sizeof codes);
		for (ssize_t i = 0; i < count; i++) {
			if (codes[i] == 'w') {
				queueEvent(ResizeEvent{ size() });
			}
			else {
				markClosed();
			}
		}
	}

	void readInput()
	{
		char bytes[1024];
		const ssize_t count = ::read(STDIN_FILENO, bytes, sizeof bytes);
		if (count > 0) {
			feedInput(std::string_view(bytes, static_cast<size_t>(count)));
		}
		else if (count == 0 || (errno != EINTR && errno != EAGAIN)) {
			markClosed();   // end of input, or the terminal is gone
		}
	}

public:
	PosixTerminal(const termios& saved, const int pipeRead, const int pipeWrite) :
		m_savedTermios{ saved }, m_signalPipe{ pipeRead, pipeWrite }
	{
		g_signalPipeWrite = pipeWrite;
		struct sigaction action {};
		action.sa_handler = onSignal;
		sigemptyset(&action.sa_mask);
		action.sa_flags = SA_RESTART;
		sigaction(SIGWINCH, &action, &m_savedWinch);
		sigaction(SIGTERM, &action, &m_savedTerm);
		sigaction(SIGHUP, &action, &m_savedHup);
		sigaction(SIGINT, &action, &m_savedInt);
	}

	~PosixTerminal() override
	{
		sigaction(SIGWINCH, &m_savedWinch, nullptr);
		sigaction(SIGTERM, &m_savedTerm, nullptr);
		sigaction(SIGHUP, &m_savedHup, nullptr);
		sigaction(SIGINT, &m_savedInt, nullptr);
		g_signalPipeWrite = -1;
		tcsetattr(STDIN_FILENO, TCSAFLUSH, &m_savedTermios);
		close(m_signalPipe[0]);
		close(m_signalPipe[1]);
	}

	[[nodiscard]] Size size() const override
	{
		winsize window{};
		if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &window) != 0 || window.ws_col == 0 || window.ws_row == 0) {
			return {};   // 80 x 24
		}
		return { window.ws_col, window.ws_row };
	}

	void write(const std::string_view text) override
	{
		const char* data = text.data();
		size_t left = text.size();
		while (left > 0) {
			const ssize_t written = ::write(STDOUT_FILENO, data, left);
			if (written < 0) {
				if (errno == EINTR) {
					continue;
				}
				if (errno == EAGAIN) {
					pollfd waitForOutput{ STDOUT_FILENO, POLLOUT, 0 };
					::poll(&waitForOutput, 1, 100);
					continue;
				}
				return;   // the terminal is gone
			}
			data += written;
			left -= static_cast<size_t>(written);
		}
	}

protected:
	void waitForInput(const std::chrono::milliseconds timeout) override
	{
		pollfd fds[2] = { { STDIN_FILENO, POLLIN, 0 }, { m_signalPipe[0], POLLIN, 0 } };
		const int ready = ::poll(fds, 2, static_cast<int>(timeout.count()));
		if (ready < 0) {
			if (errno != EINTR) {
				markClosed();
			}
			return;
		}
		if ((fds[1].revents & POLLIN) != 0) {
			handleSignals();
		}
		if ((fds[0].revents & (POLLIN | POLLHUP | POLLERR)) != 0) {
			readInput();
		}
	}
};

}   // namespace

auto makeTerminal() -> std::expected<std::unique_ptr<Terminal>, std::string>
{
	if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
		return std::unexpected("standard input and output must be a terminal, not redirected");
	}
	termios saved;
	if (tcgetattr(STDIN_FILENO, &saved) != 0) {
		return std::unexpected(std::string("cannot read the terminal settings: ") + std::strerror(errno));
	}
	int pipeFds[2];
	if (pipe(pipeFds) != 0) {
		return std::unexpected(std::string("cannot create a pipe: ") + std::strerror(errno));
	}

	termios raw = saved;
	cfmakeraw(&raw);
	raw.c_cc[VMIN] = 1;
	raw.c_cc[VTIME] = 0;
	if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0) {
		const std::string message = std::string("cannot switch the terminal to raw mode: ") + std::strerror(errno);
		close(pipeFds[0]);
		close(pipeFds[1]);
		return std::unexpected(message);
	}
	return std::make_unique<PosixTerminal>(saved, pipeFds[0], pipeFds[1]);
}

auto systemPrefersLight() -> std::optional<bool>
{
	return std::nullopt;
}
