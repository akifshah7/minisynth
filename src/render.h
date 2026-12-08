#pragma once

#include "tune.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// The synth engine's sample rate.
constexpr int kEngineSampleRate = 48000;

// How many notes an instrument can sound at once.
constexpr int kVoices = 16;

// The longest a note that is stopped by a repeat of its pitch takes to fall
// silent, in seconds.
constexpr double kMaxStopSeconds = 0.005;

// How a tune is played: once through, as `render` plays it into a file, or
// round and round its loop. Played round and round, each pass of the loop
// begins on the sample the one before ends on, loop_samples after it began,
// and what rings on after the end of a pass, releases, echoes and reverb,
// sounds over the start of the next.
enum class Play { Once, Looped };

// How long a note of the instrument takes to fall silent when it is stopped
// by a repeat of its pitch, in seconds: the instrument's attack time or
// kMaxStopSeconds, whichever is shorter. No longer than the attack, so that
// the two never add up to more than one note at its height: the new one has
// climbed no further than the old one has fallen.
double stop_seconds(const Instrument& instrument);

// Where a note sounds, in samples from the start of the tune. Each tick is
// placed on its nearest sample.
//
// A note is stopped when another note of its pitch in the same instrument
// starts while it is in its release, the sample its release starts on
// included: from the first sample of the earliest such note it falls to
// silence over the instrument's attack time or kMaxStopSeconds, whichever
// is shorter, so it is gone before the new note is at its height. A release
// that would be over by then anyway is left to finish. A note that is still
// held when the other starts is not stopped, and neither is one whose pitch
// is repeated by another instrument.
//
// In a tune that is played round and round, the notes of the next pass
// count as well: a release that rings on past the end of the loop is
// stopped by the first note of its pitch in the next pass. That is the note
// itself at the latest, so no note rings on for more than the length of the
// loop and the stop after it began. The samples are those of the first
// pass, and may lie past the end of the loop; in every later pass the note
// sounds loop_samples later than in the one before.
struct Sounding {
    std::size_t begin;    // its first sample
    std::size_t release;  // the first sample of its release, where its length ends
    std::optional<std::size_t> stopped;  // the sample it is stopped on, if it is
    std::size_t end;      // the first sample after its release, or after its stop
};
// For one note, played with the notes of its instrument.
Sounding sounding(const Tune& tune, const Instrument& instrument, const TuneNote& note,
                  Play play = Play::Once);
// For every note of the instrument, in the order they are in.
std::vector<Sounding> soundings(const Tune& tune, const Instrument& instrument, Play play = Play::Once);

// The length of the tune's loop in samples.
std::size_t loop_samples(const Tune& tune);

// How many samples the tune is, played once through: its loop, or as much
// more as the last release runs past the end of the loop, and the echoes
// and the reverb after that. The echoes are played until what is left of
// them is too quiet for a 16-bit file to hold, and the reverb for twice its
// time.
std::size_t once_through_samples(const Tune& tune);

// Whether every instrument has the voices to play its notes: false, with
// the reason in `error`, if more than kVoices notes of one instrument would
// sound at once. Each instrument has kVoices of its own, so the notes of
// another are not counted. A note sounds until its release is over. The
// reason begins with "line <n>: " for a note that was read from a file. A
// note that is stopped by a repeat of its pitch sounds only until it has
// fallen silent.
//
// For a tune that is played round and round, the notes that ring on from
// the pass before count against the voices of the next: a tune that can be
// played once through may have a note too many where its end runs into its
// start.
bool can_play(const Tune& tune, std::string& error, Play play = Play::Once);

// Plays a tune once through, from the start of its loop, at
// kEngineSampleRate: the Engine of engine.h run over the whole tune in one
// block. Every instrument plays its own notes with its own
// knobs, and the instruments are added up.
//
// Each note is its instrument's osc1_wave at the note's pitch with its
// velocity as the height of the wave. It climbs over amp_attack, holds to
// the end of its length, and then falls to silence over amp_release. A note
// written to last beyond the end of the loop ends there, as if it had been
// written to end with the loop, and its release follows. A note that is
// repeated by its own instrument during its release is stopped there
// instead of ringing on under the new one, as Sounding describes: the
// levels of the two then never add up to more than that of one note.
//
// In an instrument with a highpass the wave of each note goes through a
// high-pass filter of its own before its envelope, and can come out up to
// 2.4 times its height, though quieter. In an instrument with a cutoff it
// then goes through a low-pass filter of its own, with the instrument's
// resonance. The filtered wave swings past its height after each sharp
// edge: with no resonance a square by 9% with the cutoff at 2000 Hz or
// under, and by up to 23% with it at the top of its range. With resonance a
// note can be far taller than its velocity, most of all when its pitch sits
// on the cutoff: a square is then up to 20.2 times its height.
//
// In a tune with a delay the instruments added up are followed by their
// echoes: the first one delay time after a note at the feedback times its
// level, and each one after at the feedback times the level of the one
// before.
//
// In a tune with a reverb all of that, echoes included, is followed by a
// tail that takes the reverb time to fall by 60 dB.
//
// The result is once_through_samples long.
//
// Notes that sound together are otherwise added up as they are, however
// many there are and whichever instruments they belong to. There is no
// master level yet, so they can come out above 1 or below -1.
std::vector<float> render_tune(const Tune& tune);
