#pragma once

#include "tune.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// The synth engine's sample rate.
constexpr int kEngineSampleRate = 48000;

// How many notes the instrument can sound at once.
constexpr int kVoices = 16;

// The longest a note that is stopped by a repeat of its pitch takes to fall
// silent, in seconds.
constexpr double kMaxStopSeconds = 0.005;

// Where a note sounds, in samples from the start of the tune. Each tick is
// placed on its nearest sample.
//
// A note is stopped when another note of its pitch in the tune starts while
// it is in its release, the sample its release starts on included: from the
// first sample of the earliest such note it falls to silence over the
// tune's attack time or kMaxStopSeconds, whichever is shorter, so it is
// gone before the new note is at its height. A release that would be over
// by then anyway is left to finish. A note that is still held when the
// other starts is not stopped.
struct Sounding {
    std::size_t begin;    // its first sample
    std::size_t release;  // the first sample of its release, where its length ends
    std::optional<std::size_t> stopped;  // the sample it is stopped on, if it is
    std::size_t end;      // the first sample after its release, or after its stop
};
// For one note, played with the notes of the tune.
Sounding sounding(const Tune& tune, const TuneNote& note);
// For every note of the tune, in the order they are in.
std::vector<Sounding> soundings(const Tune& tune);

// The length of the tune's loop in samples.
std::size_t loop_samples(const Tune& tune);

// Whether the instrument has the voices to play the tune: false, with the
// reason in `error`, if more than kVoices notes would sound at once. A note
// sounds until its release is over. The reason begins with "line <n>: " for
// a note that was read from a file. A note that is stopped by a repeat of
// its pitch sounds only until it has fallen silent.
bool can_play(const Tune& tune, std::string& error);

// Plays a tune once through, from the start of its loop, at
// kEngineSampleRate. Each note is osc1_wave at the note's pitch with its
// velocity as the height of the wave. It climbs over amp_attack, holds to
// the end of its length, and then falls to silence over amp_release. A note
// written to last beyond the end of the loop ends there, as if it had been
// written to end with the loop, and its release follows. A note that is
// repeated during its release is stopped there instead of ringing on under
// the new one, as Sounding describes: the levels of the two then never add
// up to more than that of one note.
//
// In a tune with a highpass the wave of each note goes through a high-pass
// filter of its own before its envelope, and can come out up to 2.4 times
// its height, though quieter. In a tune with a cutoff it then goes through
// a low-pass filter of its own, with the tune's resonance. The
// filtered wave swings past its height after each sharp edge: with no
// resonance a square by 9% with the cutoff at 2000 Hz or under, and by up
// to 23% with it at the top of its range. With resonance a note can be far
// taller than its velocity, most of all when its pitch sits on the cutoff:
// a square is then up to 20.2 times its height.
//
// In a tune with a delay the notes added up are followed by their echoes:
// the first one delay time after a note at the feedback times its level,
// and each one after at the feedback times the level of the one before.
//
// In a tune with a reverb all of that, echoes included, is followed by a
// tail that takes the reverb time to fall by 60 dB.
//
// The result is as long as the loop, or longer by as much as the last
// release runs past the end of the loop, or the echoes of the last note
// to end, or the reverb after those. The echoes are played until what is
// left of them is too quiet for a 16-bit file to hold, and the reverb for
// twice its time.
//
// Notes that sound together are otherwise added up as they are, however
// many there are. There is no master level yet, so they can come out above 1 or
// below -1.
std::vector<float> render_tune(const Tune& tune);
