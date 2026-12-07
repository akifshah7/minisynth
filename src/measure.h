#pragma once

#include <cstddef>

// How much of one frequency is in a block of samples: the amplitude of the
// sine at `hz` that the block contains, in the same unit as the samples.
// The block is faded in and out (Hann window) before measuring, so it does
// not have to hold a whole number of cycles.
double level_at(const float* samples, std::size_t count, int sample_rate, double hz);

struct Pitch {
    bool found = false;  // false for a block that is constant or under 16 samples
    double hz = 0.0;
    double level = 0.0;  // as from level_at
};

// The strongest single frequency in a block of samples. For a tone with
// overtones this is whichever of them is loudest, usually the lowest.
Pitch strongest_frequency(const float* samples, std::size_t count, int sample_rate);
