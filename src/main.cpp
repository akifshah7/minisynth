#include "cli.h"
#include "window.h"

#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    const std::vector<std::string> args(argv + 1, argv + argc);
    return run_command_line(args, std::cout, std::cerr, show_tune);
}
