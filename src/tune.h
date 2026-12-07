#pragma once

#include "oscillator.h"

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

// What a tune file holds, as far as it can be played so far: the tempo, the
// loop length, the three knobs that are built and the notes.
struct Tune {
    double tempo = 120.0;  // beats per minute
    int bars = 1;
    Wave osc1_wave = Wave::Saw;
    double amp_attack = 0.005;    // seconds
    double amp_release = 0.3;     // seconds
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
// beginning with "line <n>: " when it lies in one line.
//
// Not everything in the format is built yet: the 14 knobs other than
// osc1_wave, amp_attack and amp_release are refused. A note that starts at
// or after the end of the loop is refused as well.
bool parse_tune(const std::string& text, Tune& tune, std::string& error);

// The same for the file at `path`.
bool read_tune(const std::string& path, Tune& tune, std::string& error);
