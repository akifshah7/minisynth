#pragma once

#include <string>

// Reads a whole word as a number, such as "440", "0.5" or "1e-3". Returns
// false, leaving `value` alone, for anything else and for infinities.
bool parse_number(const std::string& text, double& value);

// Writes a number in the fewest digits that parse_number reads back as
// exactly the same value: 120 as "120", 0.8 as "0.8".
std::string number_as_text(double value);
