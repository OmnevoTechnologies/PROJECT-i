#pragma once

// The launch tool's logic, kept separate from main() so the tests can run it.
#include <iosfwd>
#include <string>
#include <vector>

namespace launch_tool
{
	// Runs the tool with the given command-line arguments (not including the program name).
	// Normal output goes to `out`, problems to `err`. Returns 0 on success, 1 on a problem.
	int run(const std::vector<std::string>& arguments, std::ostream& out, std::ostream& err);
}
