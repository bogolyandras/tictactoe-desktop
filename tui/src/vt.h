#ifndef VT_H
#define VT_H

#include <string_view>

// The escape sequences that switch the terminal in and out of "app" mode. Both Windows (10 and
// later, with virtual terminal processing on) and POSIX terminals understand them.
namespace vt {

// Alternate screen, no auto-wrap, hidden text cursor, mouse reports with any motion in SGR format.
inline constexpr std::string_view enterApp = "\x1b[?1049h\x1b[?7l\x1b[?25l\x1b[?1003h\x1b[?1006h";

// The reverse, in the reverse order, after a reset of colors and styles.
inline constexpr std::string_view leaveApp = "\x1b[0m\x1b[?1006l\x1b[?1003l\x1b[?25h\x1b[?7h\x1b[?1049l";

}   // namespace vt

#endif // VT_H
