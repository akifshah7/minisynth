#pragma once

#include "tune.h"

#include <cstddef>
#include <string>
#include <vector>

// The synth engine's sample rate.
constexpr int kEngineSampleRate = 48000;

// How many notes the instrument can sound at once.
constexpr int kVoices = 16;

// Where a note sounds, in samples from the start of the tune. Each tick is
// placed on its nearest sample.
struct Sounding {
    std::size_t begin;    // its first sample
    std::size_t release;  // the first sample of its release, where its length ends
    std::size_t end;      // the first sample after its release
};
Sounding sounding(const Tune& tune, const TuneNote& note);

// The length of the tune's loop in samples.
std::size_t loop_samples(const Tune& tune);

// Whether the instrument has the voices to play the tune: false, with the
// reason in `error`, if more than kVoices notes would sound at once. A note
// sounds until its release is over. The reason begins with "line <n>: " for
// a note that was read from a file.
bool can_play(const Tune& tune, std::string& error);

// Plays a tune once through, from the start of its loop, at
// kEngineSampleRate. Each note is osc1_wave at the note's pitch with its
// velocity as the height of the wave. It climbs over amp_attack, holds to
// the end of its length, and then falls to silence over amp_release. A note
// written to last beyond the end of the loop ends there, as if it had been
// written to end with the loop, and its release follows.
//
// The result is as long as the loop, or longer by as much as the last
// release runs past the end of the loop.
//
// Notes that sound together are added up as they are, however many there
// are. There is no master level yet, so they can come out above 1 or
// below -1.
std::vector<float> render_tune(const Tune& tune);
