#pragma once

#include <string>

// Reads a whole word as a number, such as "440", "0.5" or "1e-3". Returns
// false, leaving `value` alone, for anything else and for infinities.
bool parse_number(const std::string& text, double& value);
