// The POSIX entry point. Arguments are already bytes, which in practice is UTF-8.
#include <string>
#include <vector>

#include "tuimain.h"

int main(const int argc, char** argv)
{
	return run(std::vector<std::string>(argv, argv + argc));
}
