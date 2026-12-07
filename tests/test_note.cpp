#include "check.h"
#include "note.h"

#include <cmath>
#include <string>

namespace {

// The number of a note name, or -1 if it is refused.
int number_of(const std::string& name) {
    int note = -1;
    return parse_note(name, note) ? note : -1;
}

void test_note_numbers() {
    CHECK(number_of("A4") == 69);
    CHECK(number_of("C4") == 60);
    CHECK(number_of("C#3") == 49);
    CHECK(number_of("F#3") == 54);
    CHECK(number_of("C0") == 12);
    CHECK(number_of("B9") == 131);

    // The twelve names in order, a semitone apart, with the octave
    // beginning at C.
    const char* names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    for (int octave = 0; octave <= 9; ++octave) {
        for (int k = 0; k < 12; ++k) {
            CHECK(number_of(names[k] + std::to_string(octave)) == 12 * (octave + 1) + k);
        }
    }
    CHECK(number_of("B3") + 1 == number_of("C4"));
}

void test_names_of_note_numbers() {
    CHECK(note_name(69) == "A4");
    CHECK(note_name(60) == "C4");
    CHECK(note_name(49) == "C#3");
    CHECK(note_name(12) == "C0");
    CHECK(note_name(131) == "B9");
    // Every note has the name that reads back as its number.
    for (int note = kLowestNote; note <= kHighestNote; ++note) {
        CHECK(number_of(note_name(note)) == note);
    }
    for (int outside : {-1, 0, 11, 132, 1000}) CHECK(note_name(outside).empty());
}

void test_not_note_names() {
    for (const char* bad : {"",    "A",    "4",   "#4",   "A#",  "H4",  "a4",  "c#3", "Bb3",
                            "Db4", "E#4",  "B#3", "C##4", "A44", "C10", "A-1", "A4 ", " A4",
                            "4A",  "A4.5", "440", "A#b",  "C♯3"}) {
        int note = 1234;
        CHECK(!parse_note(bad, note));
        CHECK(note == 1234);
    }
}

void test_pitches() {
    // Octaves of A are exact.
    CHECK(note_hz(69) == 440.0);
    CHECK(note_hz(57) == 220.0);
    CHECK(note_hz(81) == 880.0);
    CHECK(note_hz(21) == 27.5);

    CHECK(std::fabs(note_hz(60) - 261.6256) < 0.0001);   // C4
    CHECK(std::fabs(note_hz(49) - 138.5913) < 0.0001);   // C#3
    CHECK(std::fabs(note_hz(12) - 16.3516) < 0.0001);    // C0
    CHECK(std::fabs(note_hz(108) - 4186.0090) < 0.0001); // C8
    CHECK(std::fabs(note_hz(131) - 15804.2656) < 0.0001); // B9

    // Every semitone is the same ratio, and twelve of them double the pitch.
    const double semitone = std::pow(2.0, 1.0 / 12.0);
    for (int note = 12; note < 131; ++note) {
        CHECK(std::fabs(note_hz(note + 1) / note_hz(note) - semitone) < 1e-12);
    }
    for (int note = 12; note + 12 <= 131; ++note) {
        CHECK(std::fabs(note_hz(note + 12) / note_hz(note) - 2.0) < 1e-12);
    }
}

}  // namespace

int main() {
    test_note_numbers();
    test_names_of_note_numbers();
    test_not_note_names();
    test_pitches();
    return check_result();
}
