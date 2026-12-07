#pragma once

#include "tune.h"
#include "window.h"

#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

// Shows a tune in a window with the given title, as show_tune in window.h
// does. The program passes that function; the command line itself opens no
// windows, and the tests pass one that opens none either.
using ShowTune = std::function<bool(const Tune& tune, const std::string& title, const WindowEvents& events,
                                    std::string& error)>;

// Runs one command line, given without the program name, and returns the
// exit code: 0 on success, 1 if a file could not be read or written or a
// window could not be opened, 2 if the arguments are wrong. `open` shows
// its tune with `show_tune`, and fails if there is none.
int run_command_line(const std::vector<std::string>& args, std::ostream& out, std::ostream& err,
                     const ShowTune& show_tune = nullptr);
