#include "note.h"

#include <cmath>

bool parse_note(const std::string& name, int& note) {
    if (name.size() < 2 || name.size() > 3) return false;

    // Semitones above C for the letters A to G.
    static const int kAboveC[] = {9, 11, 0, 2, 4, 5, 7};
    const char letter = name.front();
    if (letter < 'A' || letter > 'G') return false;
    int semitone = kAboveC[letter - 'A'];

    if (name.size() == 3) {
        if (name[1] != '#' || letter == 'E' || letter == 'B') return false;
        ++semitone;
    }

    const char octave = name.back();
    if (octave < '0' || octave > '9') return false;

    note = 12 * (octave - '0' + 1) + semitone;
    return true;
}

std::string note_name(int note) {
    if (note < kLowestNote || note > kHighestNote) return "";
    static const char* const kNames[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return kNames[note % 12] + std::to_string(note / 12 - 1);
}

double note_hz(int note) {
    return 440.0 * std::pow(2.0, (note - 69) / 12.0);
}
