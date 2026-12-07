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

// How long a sound takes to die away: the seconds from sample `from` until
// the sound still to come is `db` quieter than the sound that was still to
// come at `from`. What is still to come is all the samples from a point to
// the end, squared and added up, which falls smoothly where the sound
// itself flutters. The samples should go on until the sound has died away:
// from samples that stop while it still sounds, the fall comes out too
// short. Returns -1 if nothing is to come at `from`.
double seconds_to_fall(const float* samples, std::size_t count, int sample_rate, std::size_t from,
                       double db);
