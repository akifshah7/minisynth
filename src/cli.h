#pragma once

#include <iosfwd>
#include <string>
#include <vector>

// Runs one command line, given without the program name, and returns the
// exit code: 0 on success, 1 if a file could not be read or written, 2 if
// the arguments are wrong.
int run_command_line(const std::vector<std::string>& args, std::ostream& out, std::ostream& err);
