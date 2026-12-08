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

// One instrument of a tune: its sound, as far as it can be played so far,
// which is the six knobs that are built, and the notes it plays.
struct Instrument {
    Wave osc1_wave = Wave::Saw;
    double amp_attack = 0.005;    // seconds
    double amp_release = 0.3;     // seconds
    // The cutoff of the low-pass filter, in Hz. An instrument without one is
    // not filtered at all. No value of the cutoff gives that: with the knob
    // at the top of its range the filter still changes the sound a little.
    std::optional<double> cutoff;
    // How far the filter raises what lies near the cutoff, 0 to 1. Only an
    // instrument with a cutoff can have one above 0.
    double resonance = 0.0;
    // The cutoff of the high-pass filter, in Hz. An instrument without one
    // has no high-pass. It does not depend on the low-pass: an instrument
    // may have either, both or neither.
    std::optional<double> highpass;
    // Sorted by start, then pitch. Each starts before the end of the loop
    // and keeps the length it was written with, which may run past it.
    std::vector<TuneNote> notes;
};

// What a tune file holds: the tempo, the loop length, the delay and the
// reverb, which are the same for everything the tune plays, and its
// instruments.
struct Tune {
    double tempo = 120.0;  // beats per minute
    int bars = 1;
    // A tune without one has no echoes.
    std::optional<TuneDelay> delay;
    // How long the reverb rings: the seconds its tail takes to fall by
    // 60 dB. A tune without one has no reverb.
    std::optional<double> reverb;
    // In the order they are in the file, which has at least one. They play
    // together, each with its own sound.
    std::vector<Instrument> instruments;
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
// A tune has one "instrument" ... "end" block or more, each with its own
// knobs and notes. A knob may be given once in each.
//
// Not everything in the format is built yet: the 12 knobs other than
// osc1_wave, highpass, cutoff, resonance, amp_attack and amp_release are
// refused. A note that starts at or after the end of the loop is refused as
// well, and so is a resonance in an instrument with no cutoff, which is not
// filtered.
bool parse_tune(const std::string& text, Tune& tune, std::string& error);

// The same for the file at `path`.
bool read_tune(const std::string& path, Tune& tune, std::string& error);

// The text of a tune file for the tune, which parse_tune reads back as the
// same tune: every number is written so that it is read as the value it
// was. The tune must be one that could have been read: it has an
// instrument, and its values are within their ranges.
//
// The tempo and the bars come first, then the delay and the reverb if the
// tune has them, then the instruments in their order. Each instrument gets
// its osc1_wave, amp_attack and amp_release whatever they are, a highpass
// and a cutoff only if it has them, since either line would change the
// sound of an instrument without, and a resonance with its cutoff. Its
// notes follow, sorted by start, then pitch, and those that are the same in
// both in the order they are in.
//
// Comments, a byte-order mark and Windows line endings are not kept, so the
// text of a file that was typed is not the text it had. The text of a file
// that was written by this is: reading it and writing it again gives the
// same bytes.
std::string tune_as_text(const Tune& tune);

// Writes that text to the file at `path`, in place of what was there. On
// failure returns false and puts the reason in `error`.
bool write_tune(const std::string& path, const Tune& tune, std::string& error);
