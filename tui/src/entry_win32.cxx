// The Windows entry point. wmain gives the arguments as UTF-16; the rest of the program takes UTF-8.
// MinGW needs -municode for it (see CMakeLists.txt).
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <string>
#include <vector>

#include "tuimain.h"

namespace {

std::string toUtf8(const wchar_t* wide)
{
	const int length = WideCharToMultiByte(CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr);
	if (length <= 1) {
		return {};
	}
	std::string utf8(static_cast<size_t>(length - 1), '\0');   // the length counts the terminating zero
	WideCharToMultiByte(CP_UTF8, 0, wide, -1, utf8.data(), length, nullptr, nullptr);
	return utf8;
}

}   // namespace

int wmain(const int argc, wchar_t** argv)
{
	std::vector<std::string> args;
	for (int i = 0; i < argc; i++) {
		args.push_back(toUtf8(argv[i]));
	}
	return run(args);
}
