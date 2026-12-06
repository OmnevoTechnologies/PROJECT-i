// physics_core_launch: load a ship file, fly a plan, print a table. See tools/launch.cpp.
#include "launch.h"

#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv)
{
	const std::vector<std::string> arguments(argv + 1, argv + argc);
	return launch_tool::run(arguments, std::cout, std::cerr);
}
