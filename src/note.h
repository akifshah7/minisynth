#pragma once

#include <string>

// The note numbers of the lowest and highest names, C0 and B9.
constexpr int kLowestNote = 12;
constexpr int kHighestNote = 131;

// Reads a note name such as "A4" or "C#3": a capital letter A to G, an
// optional # for a sharp, and an octave from 0 to 9. There are no flats, and
// no E# or B#. Octaves begin at C, so B3 is the note just below C4, and C4
// is middle C.
//
// On success puts the note's number in `note`, counted in semitones with
// A4 as 69 and C4 as 60, and returns true. Anything else returns false.
bool parse_note(const std::string& name, int& note);

// The name of a note number from kLowestNote to kHighestNote, as parse_note
// reads it: 69 is "A4" and 49 is "C#3". Any other number gives "".
std::string note_name(int note);

// The pitch of a note number in Hz, with A4 (69) at 440 Hz and each
// semitone a twelfth of an octave.
double note_hz(int note);
