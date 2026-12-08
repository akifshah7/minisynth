#pragma once

#include "oscillator.h"

#include <optional>
#include <string>
#include <vector>

// The tune file's units: 96 ticks to a beat and 4 beats to a bar.
constexpr int kTicksPerBeat = 96;
constexpr int kBeatsPerBar = 4;

constexpr double kMinTempo = 20.0;
constexpr double kMaxTempo = 400.0;
constexpr int kMinBars = 1;
constexpr int kMaxBars = 64;

struct TuneNote {
    int start = 0;          // ticks from the start of the loop
    int length = 0;         // ticks
    int pitch = 0;          // note number, with A4 as 69
    double velocity = 0.0;  // 0 to 1
    int line = 0;           // the line of the file it was read from, or 0
};

// The delay of a tune: echoes of everything it plays.
struct TuneDelay {
    double seconds = 0.0;   // from a sound to its first echo, and between echoes
    double feedback = 0.0;  // the level of each echo against the one before, 0 to 0.9
};

// What a tune file holds, as far as it can be played so far: the tempo, the
// loop length, the delay, the reverb, the six knobs that are built and the
// notes.
struct Tune {
    double tempo = 120.0;  // beats per minute
    int bars = 1;
    // A tune without one has no echoes.
    std::optional<TuneDelay> delay;
    // How long the reverb rings: the seconds its tail takes to fall by
    // 60 dB. A tune without one has no reverb.
    std::optional<double> reverb;
    Wave osc1_wave = Wave::Saw;
    double amp_attack = 0.005;    // seconds
    double amp_release = 0.3;     // seconds
    // The cutoff of the low-pass filter, in Hz. A tune without one is not
    // filtered at all. No value of the cutoff gives that: with the knob at
    // the top of its range the filter still changes the sound a little.
    std::optional<double> cutoff;
    // How far the filter raises what lies near the cutoff, 0 to 1. Only a
    // tune with a cutoff can have one above 0.
    double resonance = 0.0;
    // The cutoff of the high-pass filter, in Hz. A tune without one has no
    // high-pass. It does not depend on the low-pass: a tune may have
    // either, both or neither.
    std::optional<double> highpass;
    // Sorted by start, then pitch. Each starts before the end of the loop
    // and keeps the length it was written with, which may run past it.
    std::vector<TuneNote> notes;
};

// The length of the tune's loop in ticks.
int loop_ticks(const Tune& tune);

// Whether the note is written to last beyond the end of the loop. Such a
// note is cut off there when the tune is played.
bool runs_past_loop(const Tune& tune, const TuneNote& note);

// Reads the text of a tune file, in the format DESIGN.md describes. On
// failure returns false, leaves `tune` alone and puts the reason in `error`,
// beginning with "line <n>: " when it lies in one line. A UTF-8 byte-order
// mark at the very start of the text is skipped.
//
// Not everything in the format is built yet: the 12 knobs other than
// osc1_wave, highpass, cutoff, resonance, amp_attack and amp_release are
// refused. A
// note that starts at or after the end of the loop is refused as well, and
// so is a resonance in a tune with no cutoff, which is not filtered.
bool parse_tune(const std::string& text, Tune& tune, std::string& error);

// The same for the file at `path`.
bool read_tune(const std::string& path, Tune& tune, std::string& error);
