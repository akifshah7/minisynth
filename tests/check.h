#pragma once

#include <cstdio>

inline int check_failures = 0;

// Reports a failed condition with its file and line and keeps going, so one
// run shows every failure.
#define CHECK(condition)                                                                    \
    do {                                                                                    \
        if (!(condition)) {                                                                 \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #condition); \
            ++check_failures;                                                               \
        }                                                                                   \
    } while (0)

// Return this from main: 0 when every CHECK passed, 1 otherwise.
inline int check_result() {
    if (check_failures > 0) {
        std::fprintf(stderr, "%d check(s) failed\n", check_failures);
        return 1;
    }
    return 0;
}
