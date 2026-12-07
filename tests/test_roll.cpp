#include "check.h"
#include "note.h"
#include "roll.h"
#include "tune.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr int kWidth = 1024;
constexpr int kHeight = 640;
constexpr int kTwoBars = 2 * kBeatsPerBar * kTicksPerBeat;

int note_number(const std::string& name) {
    int note = 0;
    CHECK(parse_note(name, note));
    return note;
}

TuneNote note(int start, int length, const std::string& name) {
    return {start, length, note_number(name), 0.5, 0};
}

// The C major scale of tunes/scale.txt: a note to a beat over two bars.
std::vector<TuneNote> scale() {
    std::vector<TuneNote> notes;
    int start = 0;
    for (const char* name : {"C4", "D4", "E4", "F4", "G4", "A4", "B4", "C5"}) {
        notes.push_back(note(start, kTicksPerBeat, name));
        start += kTicksPerBeat;
    }
    return notes;
}

Image drawn(const std::vector<TuneNote>& notes, int loop_ticks = kTwoBars) {
    const Image image = draw_roll(notes, fit_roll(notes, loop_ticks, kWidth, kHeight));
    CHECK(image.width == kWidth);
    CHECK(image.height == kHeight);
    CHECK(image.pixels.size() == static_cast<std::size_t>(kWidth) * kHeight);
    return image;
}


long count(const Image& image, std::uint32_t colour) {
    return std::count(image.pixels.begin(), image.pixels.end(), colour);
}

long count_note_pixels(const Image& image) {
    return count(image, kRollNote) + count(image, kRollNoteEdge);
}

long count_in_row(const Image& image, int y, std::uint32_t colour) {
    long found = 0;
    for (int x = 0; x < image.width; ++x) {
        if (image.at(x, y) == colour) ++found;
    }
    return found;
}

long area(const RollBox& box) {
    return static_cast<long>(box.right - box.left) * (box.bottom - box.top);
}

// Whether the box is filled with a note: the edge colour round the outside
// and the note colour within.
bool holds_a_note(const Image& image, const RollBox& box) {
    for (int y = box.top; y < box.bottom; ++y) {
        for (int x = box.left; x < box.right; ++x) {
            const bool edge = x == box.left || x == box.right - 1 || y == box.top || y == box.bottom - 1;
            if (image.at(x, y) != (edge ? kRollNoteEdge : kRollNote)) return false;
        }
    }
    return true;
}

void test_the_loop_is_spread_over_the_width() {
    const RollLayout layout = fit_roll({}, kTwoBars, kWidth, kHeight);
    CHECK(layout.tick_x(0) == kRollKeysWidth);
    CHECK(layout.tick_x(kTwoBars) == kWidth);
    // 968 pixels for 768 ticks: the second bar begins halfway, a beat is 121
    // pixels and a sixteenth 30.25, rounded.
    CHECK(layout.tick_x(384) == kRollKeysWidth + 484);
    CHECK(layout.tick_x(96) == kRollKeysWidth + 121);
    CHECK(layout.tick_x(24) == kRollKeysWidth + 30);
    CHECK(layout.tick_x(72) == kRollKeysWidth + 91);
    bool in_order = true;
    for (int tick = 0; tick < kTwoBars; ++tick) {
        const int step = layout.tick_x(tick + 1) - layout.tick_x(tick);
        if (step < 1 || step > 2) in_order = false;
    }
    CHECK(in_order);

    // The longest loop, 64 bars, still ends at the right edge.
    const int longest = kMaxBars * kBeatsPerBar * kTicksPerBeat;
    const RollLayout long_layout = fit_roll({}, longest, kWidth, kHeight);
    CHECK(long_layout.tick_x(0) == kRollKeysWidth);
    CHECK(long_layout.tick_x(longest) == kWidth);
    CHECK(long_layout.tick_x(longest / 2) == kRollKeysWidth + 484);
}

void test_the_rows_are_fitted_to_the_notes() {
    // The scale spans 13 notes, C4 to C5. With rows of the full 20 pixels
    // 32 fit, so 9 are spare above C5 and 10 below C4.
    const RollLayout layout = fit_roll(scale(), kTwoBars, kWidth, kHeight);
    CHECK(layout.row_height == kRollMaxRowHeight);
    CHECK(layout.rows == 32);
    CHECK(layout.top_note == note_number("A5"));
    CHECK(layout.note_y(note_number("A5")) == 0);
    CHECK(layout.note_y(note_number("C5")) == 180);
    CHECK(layout.note_y(note_number("C4")) == 420);
    CHECK(layout.shows(note_number("D3")));
    CHECK(!layout.shows(note_number("C#3")));
    CHECK(!layout.shows(note_number("A#5")));

    // Without notes it is the octave of middle C that sits in the middle.
    const RollLayout empty = fit_roll({}, kTwoBars, kWidth, kHeight);
    CHECK(empty.row_height == kRollMaxRowHeight);
    CHECK(empty.rows == 32);
    CHECK(empty.top_note == note_number("A5"));

    // tunes/chords.txt runs from F2 to A4, 29 notes: with two spare rows at
    // each end that is 33 rows of 19 pixels. Its 13 pixels left over show the
    // top of a 34th row.
    const std::vector<TuneNote> wide = {note(0, 96, "F2"), note(0, 96, "A4")};
    const RollLayout wide_layout = fit_roll(wide, kTwoBars, kWidth, kHeight);
    CHECK(wide_layout.row_height == 19);
    CHECK(wide_layout.top_note == note_number("B4"));
    CHECK(wide_layout.rows == 34);
    CHECK(wide_layout.note_y(note_number("F2")) + wide_layout.row_height <= kHeight - 2 * 19);

    // Every note there is: 120 rows of 5 pixels from B9 down to C0, and
    // nothing under C0.
    const std::vector<TuneNote> all = {note(0, 96, "C0"), note(0, 96, "B9")};
    const RollLayout all_layout = fit_roll(all, kTwoBars, kWidth, kHeight);
    CHECK(all_layout.row_height == 5);
    CHECK(all_layout.rows == 120);
    CHECK(all_layout.top_note == kHighestNote);
    CHECK(all_layout.note_y(kLowestNote) == 595);
    const Image image = draw_roll(all, all_layout);
    CHECK(holds_a_note(image, note_box(all_layout, all[0])));
    CHECK(holds_a_note(image, note_box(all_layout, all[1])));
    CHECK(image.at(500, 599) != kRollEmpty);
    CHECK(image.at(500, 600) == kRollEmpty);
    CHECK(image.at(5, 600) == kRollEmpty);
    CHECK(image.at(500, kHeight - 1) == kRollEmpty);

    // Notes at one end of the range get their spare rows on the other side.
    const RollLayout low = fit_roll({note(0, 96, "C0")}, kTwoBars, kWidth, kHeight);
    CHECK(low.rows == 32);
    CHECK(low.top_note == kLowestNote + 31);
    const RollLayout high = fit_roll({note(0, 96, "B9")}, kTwoBars, kWidth, kHeight);
    CHECK(high.rows == 32);
    CHECK(high.top_note == kHighestNote);
}

void test_each_note_is_drawn_in_its_place() {
    const std::vector<TuneNote> notes = scale();
    const RollLayout layout = fit_roll(notes, kTwoBars, kWidth, kHeight);
    const Image image = drawn(notes);

    // C4 on the first beat: from the keyboard to the second beat line, in
    // the row 21 below the top, under that row's line.
    const RollBox first = note_box(layout, notes[0]);
    CHECK(first.left == kRollKeysWidth);
    CHECK(first.right == kRollKeysWidth + 121);
    CHECK(first.top == 421);
    CHECK(first.bottom == 440);
    // C5 on the last beat ends at the right edge, 12 rows higher.
    const RollBox last = note_box(layout, notes[7]);
    CHECK(last.left == kRollKeysWidth + 847);
    CHECK(last.right == kWidth);
    CHECK(last.top == 181);
    CHECK(last.bottom == 200);

    long expected = 0;
    for (std::size_t i = 0; i < notes.size(); ++i) {
        const RollBox box = note_box(layout, notes[i]);
        CHECK(holds_a_note(image, box));
        expected += area(box);
        if (i > 0) {
            // Each note begins where the one before ends, and higher up.
            const RollBox before = note_box(layout, notes[i - 1]);
            CHECK(box.left == before.right);
            CHECK(box.bottom <= before.top);
        }
    }
    // Nothing else is in the colours of a note.
    CHECK(count_note_pixels(image) == expected);
    CHECK(count_note_pixels(drawn({})) == 0);

    // Notes that sound together are one above the other, and a note twice
    // as long is twice as wide.
    const std::vector<TuneNote> chord = {note(96, 96, "C4"), note(96, 192, "E4"), note(96, 96, "G4")};
    const RollLayout chord_layout = fit_roll(chord, kTwoBars, kWidth, kHeight);
    const Image chord_image = drawn(chord);
    const RollBox c = note_box(chord_layout, chord[0]);
    const RollBox e = note_box(chord_layout, chord[1]);
    const RollBox g = note_box(chord_layout, chord[2]);
    CHECK(c.left == e.left && e.left == g.left);
    CHECK(c.top - e.top == 4 * chord_layout.row_height);
    CHECK(e.top - g.top == 3 * chord_layout.row_height);
    CHECK(c.right - c.left == 121);
    CHECK(e.right - e.left == 242);
    CHECK(holds_a_note(chord_image, c) && holds_a_note(chord_image, e) && holds_a_note(chord_image, g));
    CHECK(count_note_pixels(chord_image) == area(c) + area(e) + area(g));

    // The picture does not depend on the order the notes come in.
    std::vector<TuneNote> backwards = notes;
    std::reverse(backwards.begin(), backwards.end());
    CHECK(drawn(backwards).pixels == image.pixels);
}

void test_a_note_past_the_end_of_the_loop_is_cut_off_there() {
    constexpr int kOneBar = kBeatsPerBar * kTicksPerBeat;
    const std::vector<TuneNote> fits = {note(0, 96, "C4"), note(288, 96, "A4")};
    for (int length : {97, 400, 1000000000}) {
        const std::vector<TuneNote> cut = {note(0, 96, "C4"), note(288, length, "A4")};
        const RollLayout layout = fit_roll(cut, kOneBar, kWidth, kHeight);
        CHECK(note_box(layout, cut[1]).right == kWidth);
        CHECK(drawn(cut, kOneBar).pixels == drawn(fits, kOneBar).pixels);
    }

    // A note that starts at or after the end of the loop is not drawn, nor
    // is one that has no row.
    const std::vector<TuneNote> one = {note(0, 96, "C4")};
    const RollLayout layout = fit_roll(one, kOneBar, kWidth, kHeight);
    const Image image = draw_roll(one, layout);
    for (const TuneNote& extra : {note(kOneBar, 96, "C4"), note(kOneBar + 500, 96, "E4"),
                                  note(0, 96, "C8"), note(0, 96, "C0")}) {
        CHECK(draw_roll({one[0], extra}, layout).pixels == image.pixels);
    }
}

void test_a_short_note_in_a_long_loop_still_shows() {
    // In 64 bars a tick is 0.04 of a pixel.
    const int longest = kMaxBars * kBeatsPerBar * kTicksPerBeat;
    const std::vector<TuneNote> notes = {note(0, 1, "C4"), note(1000, 12, "E4"),
                                         note(longest - 1, 1, "G4")};
    const RollLayout layout = fit_roll(notes, longest, kWidth, kHeight);
    const Image image = drawn(notes, longest);
    long expected = 0;
    for (const TuneNote& each : notes) {
        const RollBox box = note_box(layout, each);
        CHECK(box.right - box.left == 2);
        CHECK(box.left >= kRollKeysWidth);
        CHECK(box.right <= kWidth);
        expected += area(box);
        // Too narrow for an edge: it is the note's colour all through.
        bool filled = true;
        for (int y = box.top; y < box.bottom; ++y) {
            if (image.at(box.left, y) != kRollNote || image.at(box.left + 1, y) != kRollNote) filled = false;
        }
        CHECK(filled);
    }
    CHECK(note_box(layout, notes[0]).left == kRollKeysWidth);
    CHECK(note_box(layout, notes[2]).right == kWidth);
    CHECK(count(image, kRollNote) == expected);
}

void test_lines_mark_bars_beats_and_sixteenths() {
    const std::vector<TuneNote> notes = scale();
    const RollLayout layout = fit_roll(notes, kTwoBars, kWidth, kHeight);
    const Image image = drawn(notes);

    // Along a row of pixels with no note in it and no line between rows:
    // 2 bars, the 6 other beats and the 24 other sixteenths.
    const int y = 5;
    CHECK(count_in_row(image, y, kRollBarLine) == 2);
    CHECK(count_in_row(image, y, kRollBeatLine) == 6);
    CHECK(count_in_row(image, y, kRollSixteenthLine) == 24);
    CHECK(image.at(layout.tick_x(0), y) == kRollBarLine);
    CHECK(image.at(layout.tick_x(384), y) == kRollBarLine);
    CHECK(image.at(layout.tick_x(96), y) == kRollBeatLine);
    CHECK(image.at(layout.tick_x(672), y) == kRollBeatLine);
    CHECK(image.at(layout.tick_x(24), y) == kRollSixteenthLine);
    CHECK(image.at(layout.tick_x(744), y) == kRollSixteenthLine);

    // A line runs from the top of the picture to the bottom, behind the
    // notes: G4 begins on the second bar line.
    const int bar_x = layout.tick_x(384);
    const RollBox g = note_box(layout, notes[4]);
    CHECK(g.left == bar_x);
    bool whole = true;
    for (int line_y = 0; line_y < kHeight; ++line_y) {
        const bool in_note = line_y >= g.top && line_y < g.bottom;
        if (image.at(bar_x, line_y) != (in_note ? kRollNoteEdge : kRollBarLine)) whole = false;
    }
    CHECK(whole);

    // Lines too close together to tell apart are left out: 8 bars have
    // their beats 30 pixels apart and their sixteenths 7.6, and 64 bars
    // have their beats 3.8 apart.
    const Image eight = drawn({}, 8 * kBeatsPerBar * kTicksPerBeat);
    CHECK(count_in_row(eight, y, kRollBarLine) == 8);
    CHECK(count_in_row(eight, y, kRollBeatLine) == 24);
    CHECK(count_in_row(eight, y, kRollSixteenthLine) == 0);
    const Image longest = drawn({}, kMaxBars * kBeatsPerBar * kTicksPerBeat);
    CHECK(count_in_row(longest, y, kRollBarLine) == 64);
    CHECK(count_in_row(longest, y, kRollBeatLine) == 0);
    CHECK(count_in_row(longest, y, kRollSixteenthLine) == 0);
}

void test_rows_and_keyboard_follow_the_piano() {
    const RollLayout layout = fit_roll({}, kTwoBars, kWidth, kHeight);
    const Image image = drawn({});
    // Columns inside the first sixteenth of the roll, on a black key, and on
    // the white part of the keyboard beyond the black keys.
    const int roll_x = kRollKeysWidth + 10;
    const int black_x = 5;
    const int white_x = kRollKeysWidth - 18;

    const std::string black_names[] = {"C#", "D#", "F#", "G#", "A#"};
    for (int pitch = layout.top_note; pitch > layout.top_note - 32; --pitch) {
        const int top = layout.note_y(pitch);
        bool black = false;
        for (const std::string& name : black_names) {
            for (char octave : {'3', '4', '5'}) {
                if (pitch == note_number(name + octave)) black = true;
            }
        }
        CHECK(image.at(roll_x, top + 5) == (black ? kRollBlackRow : kRollWhiteRow));
        CHECK(image.at(black_x, top + 5) == (black ? kRollBlackKey : kRollWhiteKey));
        CHECK(image.at(white_x, top + 5) == kRollWhiteKey);
        // Two white keys meet at the middle of the black key between them,
        // or between the rows where there is none: above a B and above an E.
        const bool white_above = pitch % 12 == 11 || pitch % 12 == 4;
        CHECK((image.at(white_x, top + 10) == kRollKeyLine) == black);
        CHECK((image.at(white_x, top) == kRollKeyLine) == white_above);
        CHECK((image.at(black_x, top) == kRollKeyLine) == white_above);
        // The line along the top of a row is lighter where an octave begins.
        CHECK(image.at(roll_x, top) == (pitch % 12 == 11 ? kRollOctaveLine : kRollRowLine));
    }
    CHECK(image.at(roll_x, layout.note_y(note_number("B4"))) == kRollOctaveLine);
    CHECK(image.at(roll_x, layout.note_y(note_number("B3"))) == kRollOctaveLine);
    CHECK(image.at(roll_x, layout.note_y(note_number("C4"))) == kRollRowLine);

    // The dot is on the key of middle C and nowhere else.
    const int c4 = layout.note_y(note_number("C4"));
    CHECK(count(image, kRollMiddleC) == 36);
    long on_the_key = 0;
    for (int y = c4; y < c4 + layout.row_height; ++y) {
        for (int x = kRollKeysWidth / 2; x < kRollKeysWidth; ++x) {
            if (image.at(x, y) == kRollMiddleC) ++on_the_key;
        }
    }
    CHECK(on_the_key == 36);
    // A roll that does not reach down to middle C has no dot.
    CHECK(count(drawn({note(0, 96, "C8")}), kRollMiddleC) == 0);

    // The keyboard and the rows fill the picture, the top of a last row
    // included when the rows do not divide the height.
    const std::vector<TuneNote> wide = {note(0, 96, "F2"), note(0, 96, "A4")};
    const Image wide_image = drawn(wide);
    CHECK(count(wide_image, kRollEmpty) == 0);
    CHECK(count(image, kRollEmpty) == 0);
}

// The notes after a click at a pixel, with what the click reported.
struct Clicked {
    bool added_one = false;
    TuneNote added;
    std::vector<TuneNote> notes;
};

Clicked click(const RollLayout& layout, std::vector<TuneNote> notes, int x, int y) {
    Clicked result;
    result.added.pitch = -1;
    result.added_one = add_note_at(layout, notes, x, y, result.added);
    result.notes = std::move(notes);
    return result;
}

bool same_note(const TuneNote& a, const TuneNote& b) {
    return a.start == b.start && a.length == b.length && a.pitch == b.pitch && a.velocity == b.velocity;
}

bool sorted(const std::vector<TuneNote>& notes) {
    return std::is_sorted(notes.begin(), notes.end(), [](const TuneNote& a, const TuneNote& b) {
        return a.start != b.start ? a.start < b.start : a.pitch < b.pitch;
    });
}

void test_a_pixel_knows_its_tick_and_its_note() {
    // Each column of the roll shows the tick the drawing put there, for a
    // loop with more pixels than ticks and for one with 25 ticks to a pixel,
    // where it is the last of them.
    const int longest = kMaxBars * kBeatsPerBar * kTicksPerBeat;
    for (int loop : {kTwoBars, longest}) {
        const RollLayout layout = fit_roll({}, loop, kWidth, kHeight);
        bool agrees = true;
        for (int x = kRollKeysWidth; x < kWidth; ++x) {
            const int tick = layout.tick_at(x);
            if (tick < 0 || tick >= loop) agrees = false;
            if (layout.tick_x(tick) > x) agrees = false;
            if (tick + 1 < loop && layout.tick_x(tick + 1) <= x) agrees = false;
        }
        CHECK(agrees);
    }
    const RollLayout layout = fit_roll(scale(), kTwoBars, kWidth, kHeight);
    CHECK(layout.tick_at(kRollKeysWidth) == 0);
    CHECK(layout.tick_at(kWidth - 1) == kTwoBars - 1);
    const RollLayout long_layout = fit_roll({}, longest, kWidth, kHeight);
    CHECK(long_layout.tick_at(kRollKeysWidth) == 12);
    CHECK(long_layout.tick_at(kRollKeysWidth + 1) == 38);
    CHECK(long_layout.tick_at(kWidth - 1) == 24563);
    CHECK(layout.tick_at(layout.tick_x(384)) == 384);
    CHECK(layout.tick_at(layout.tick_x(384) - 1) == 383);

    // Each line of pixels is in the row of one note: 20 lines to a row from
    // A5 at the top.
    CHECK(layout.note_at(0) == note_number("A5"));
    CHECK(layout.note_at(19) == note_number("A5"));
    CHECK(layout.note_at(20) == note_number("G#5"));
    CHECK(layout.note_at(420) == note_number("C4"));
    CHECK(layout.note_at(439) == note_number("C4"));
    CHECK(layout.note_at(639) == note_number("D3"));
    CHECK(layout.note_at(640) == note_number("C#3"));
    CHECK(layout.note_at(-1) == note_number("A#5"));
    bool rows_agree = true;
    for (int y = 0; y < kHeight; ++y) {
        const int top = layout.note_y(layout.note_at(y));
        if (y < top || y >= top + layout.row_height) rows_agree = false;
    }
    CHECK(rows_agree);
}

void test_a_click_on_the_grid_adds_a_note() {
    const std::vector<TuneNote> notes = scale();
    const RollLayout layout = fit_roll(notes, kTwoBars, kWidth, kHeight);

    // In the scale a sixteenth is 30.25 pixels wide and a row 20 tall. The
    // pixel at 700, 150 is 644 pixels into the roll, in the 22nd sixteenth,
    // which begins at tick 504, and in the 8th row, D5.
    const Clicked one = click(layout, notes, 700, 150);
    CHECK(one.added_one);
    CHECK(same_note(one.added, {504, kTicksPerBeat / 4, note_number("D5"), 0.8, 0}));
    CHECK(one.added.line == 0);
    CHECK(one.notes.size() == 9);
    CHECK(sorted(one.notes));
    // It went in between the A4 on tick 480 and the B4 on tick 576, and
    // the eight notes of the scale are as they were.
    CHECK(same_note(one.notes[6], one.added));
    for (std::size_t i = 0; i < notes.size(); ++i) {
        CHECK(same_note(one.notes[i < 6 ? i : i + 1], notes[i]));
    }

    // The picture then has the new note where the click was, and nothing
    // else has changed.
    const Image before = draw_roll(notes, layout);
    const Image after = draw_roll(one.notes, layout);
    const RollBox box = note_box(layout, one.added);
    CHECK(box.left == layout.tick_x(504) && box.right == layout.tick_x(528));
    CHECK(box.left <= 700 && 700 < box.right && box.top <= 150 && 150 < box.bottom);
    CHECK(holds_a_note(after, box));
    long changed = 0;
    for (std::size_t i = 0; i < after.pixels.size(); ++i) {
        if (after.pixels[i] != before.pixels[i]) ++changed;
    }
    CHECK(changed == area(box));

    // Wherever in a sixteenth and a row the click falls, the note is the
    // same, and the pixel clicked is inside the note or on the line along
    // the top of its row.
    bool same_everywhere = true;
    for (int x = layout.tick_x(504); x < layout.tick_x(528); ++x) {
        for (int y = 140; y < 160; ++y) {
            const Clicked each = click(layout, notes, x, y);
            if (!each.added_one || !same_note(each.added, one.added)) same_everywhere = false;
        }
    }
    CHECK(same_everywhere);
    // One pixel further on any side it is the next sixteenth or row.
    CHECK(click(layout, notes, layout.tick_x(504) - 1, 150).added.start == 480);
    CHECK(click(layout, notes, layout.tick_x(528), 150).added.start == 528);
    CHECK(click(layout, notes, 700, 139).added.pitch == note_number("D#5"));
    CHECK(click(layout, notes, 700, 160).added.pitch == note_number("C#5"));

    // The four corners of the grid.
    CHECK(same_note(click(layout, notes, kRollKeysWidth, 0).added, {0, 24, note_number("A5"), 0.8, 0}));
    CHECK(same_note(click(layout, notes, kWidth - 1, 0).added, {744, 24, note_number("A5"), 0.8, 0}));
    CHECK(same_note(click(layout, notes, kRollKeysWidth, kHeight - 1).added, {0, 24, note_number("D3"), 0.8, 0}));
    CHECK(same_note(click(layout, notes, kWidth - 1, kHeight - 1).added, {744, 24, note_number("D3"), 0.8, 0}));

    // Notes added one after another stay in order, whatever order they are
    // clicked in.
    std::vector<TuneNote> many = notes;
    TuneNote added;
    for (const auto& [x, y] : {std::pair{900, 30}, std::pair{60, 600}, std::pair{60, 30}, std::pair{500, 500},
                               std::pair{500, 100}, std::pair{60, 300}}) {
        CHECK(add_note_at(layout, many, x, y, added));
        CHECK(sorted(many));
    }
    CHECK(many.size() == 14);

    // In the longest loop a sixteenth is under a pixel wide, and the note is
    // still on the sixteenth under the click.
    const int longest = kMaxBars * kBeatsPerBar * kTicksPerBeat;
    const RollLayout long_layout = fit_roll({}, longest, kWidth, kHeight);
    for (int x : {kRollKeysWidth, 300, 777, kWidth - 1}) {
        const Clicked far = click(long_layout, {}, x, 300);
        CHECK(far.added_one);
        CHECK(far.added.start % 24 == 0);
        CHECK(far.added.start <= long_layout.tick_at(x) && long_layout.tick_at(x) < far.added.start + 24);
        CHECK(far.added.start + far.added.length <= longest);
    }
}

void test_a_click_elsewhere_adds_nothing() {
    const std::vector<TuneNote> notes = scale();
    const RollLayout layout = fit_roll(notes, kTwoBars, kWidth, kHeight);
    const auto nothing = [&](const RollLayout& where, const std::vector<TuneNote>& given, int x, int y) {
        const Clicked result = click(where, given, x, y);
        return !result.added_one && result.added.pitch == -1 && result.notes.size() == given.size();
    };

    // On a note that is there: anywhere along the C4 on the first beat, the
    // line along the top of its row included, and on its last pixel.
    const RollBox c4 = note_box(layout, notes[0]);
    CHECK(nothing(layout, notes, c4.left, c4.top));
    CHECK(nothing(layout, notes, c4.left + 60, c4.top + 9));
    CHECK(nothing(layout, notes, c4.right - 1, c4.bottom - 1));
    CHECK(nothing(layout, notes, c4.left + 60, c4.top - 1));
    // Just past its end, and in the rows above and below, there is room.
    CHECK(click(layout, notes, c4.right, c4.top + 9).added.start == 96);
    CHECK(click(layout, notes, c4.left + 60, c4.top - 2).added.pitch == note_number("C#4"));
    CHECK(click(layout, notes, c4.left + 60, c4.bottom).added.pitch == note_number("B3"));
    // A second click in the same place finds the note the first one left.
    const Clicked first = click(layout, notes, 700, 150);
    CHECK(nothing(layout, first.notes, 700, 150));
    CHECK(nothing(layout, first.notes, 705, 145));

    // On the keyboard and outside the picture.
    CHECK(nothing(layout, notes, 0, 150));
    CHECK(nothing(layout, notes, kRollKeysWidth - 1, 150));
    CHECK(nothing(layout, notes, -5, 150));
    CHECK(nothing(layout, notes, kWidth, 150));
    CHECK(nothing(layout, notes, 700, -1));
    CHECK(nothing(layout, notes, 700, kHeight));

    // Under the lowest row, where the rows stop at C0.
    const std::vector<TuneNote> all = {note(0, 96, "C0"), note(0, 96, "B9")};
    const RollLayout all_layout = fit_roll(all, kTwoBars, kWidth, kHeight);
    CHECK(click(all_layout, all, 700, 599).added.pitch == kLowestNote);
    CHECK(nothing(all_layout, all, 700, 600));
    CHECK(nothing(all_layout, all, 700, 639));
    CHECK(click(all_layout, all, 700, 0).added.pitch == kHighestNote);
}

// The scale with the D5 a click at 700, 150 adds, and a layout fitted to the
// scale alone, as the window has it after that click.
struct ScaleWithD5 {
    RollLayout layout;
    std::vector<TuneNote> notes;
};

ScaleWithD5 scale_with_d5() {
    ScaleWithD5 roll;
    roll.notes = scale();
    roll.layout = fit_roll(roll.notes, kTwoBars, kWidth, kHeight);
    TuneNote added;
    CHECK(add_note_at(roll.layout, roll.notes, 700, 150, added));
    return roll;
}

bool same_notes(const std::vector<TuneNote>& a, const std::vector<TuneNote>& b) {
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), same_note);
}

// The notes without the one at `index`.
std::vector<TuneNote> without(std::vector<TuneNote> notes, std::size_t index) {
    notes.erase(notes.begin() + static_cast<std::ptrdiff_t>(index));
    return notes;
}

void test_a_note_is_picked_up_by_any_pixel_of_it() {
    const ScaleWithD5 roll = scale_with_d5();
    const RollBox d5 = note_box(roll.layout, roll.notes[6]);
    RollDrag drag;
    for (const auto& [x, y] : {std::pair{d5.left, d5.top}, std::pair{d5.right - 1, d5.bottom - 1},
                               std::pair{705, 150}, std::pair{705, d5.top - 1}}) {
        drag = RollDrag{};
        CHECK(pick_up_note(roll.layout, roll.notes, x, y, drag));
        CHECK(drag.index == 6);
        CHECK(same_note(drag.from, {504, 24, note_number("D5"), 0.8, 0}));
    }
    // The C4 the tune began with, a beat long, by its far end.
    CHECK(pick_up_note(roll.layout, roll.notes, 170, 430, drag));
    CHECK(drag.index == 0);
    CHECK(same_note(drag.from, roll.notes[0]));

    // Not by a pixel beside it, above or below it, on the keyboard or
    // outside the picture.
    for (const auto& [x, y] : {std::pair{d5.left - 1, 150}, std::pair{d5.right, 150}, std::pair{705, d5.top - 2},
                               std::pair{705, d5.bottom}, std::pair{30, 430}, std::pair{-1, 430},
                               std::pair{705, -1}, std::pair{kWidth, 150}, std::pair{705, kHeight}}) {
        CHECK(!pick_up_note(roll.layout, roll.notes, x, y, drag));
    }

    // Where two notes lie over each other it is the one drawn on top, the
    // later of them in the list.
    const std::vector<TuneNote> two = {note(0, 192, "C4"), note(96, 48, "C4"), note(96, 96, "E4")};
    const RollLayout layout = fit_roll(two, kTwoBars, kWidth, kHeight);
    const int c4_y = layout.note_y(note_number("C4")) + 10;
    CHECK(pick_up_note(layout, two, layout.tick_x(96) + 5, c4_y, drag));
    CHECK(drag.index == 1);
    CHECK(pick_up_note(layout, two, layout.tick_x(96) - 5, c4_y, drag));
    CHECK(drag.index == 0);
    CHECK(pick_up_note(layout, two, layout.tick_x(144) + 5, c4_y, drag));
    CHECK(drag.index == 0);
    const Image image = draw_roll(two, layout);
    CHECK(holds_a_note(image, note_box(layout, two[1])));
}

void test_a_dragged_note_follows_the_pointer() {
    ScaleWithD5 roll = scale_with_d5();
    const std::vector<TuneNote> others = without(roll.notes, 6);
    const Image before = draw_roll(roll.notes, roll.layout);

    // The D5 on tick 504 picked up at 705, 150 and taken to 770, 230: that
    // is 65 pixels to the right, across two of the lines 30.25 pixels apart,
    // and 80 pixels down, four rows of 20. It ends on tick 552 as A#4.
    RollDrag drag;
    CHECK(pick_up_note(roll.layout, roll.notes, 705, 150, drag));
    CHECK(drag_note_to(roll.layout, roll.notes, drag, 770, 230));
    const TuneNote moved = {552, 24, note_number("A#4"), 0.8, 0};
    CHECK(same_note(roll.notes[drag.index], moved));
    CHECK(same_note(drag.from, {504, 24, note_number("D5"), 0.8, 0}));
    CHECK(roll.notes.size() == 9);
    CHECK(sorted(roll.notes));
    // It is still the seventh note, and the others are as they were.
    CHECK(drag.index == 6);
    CHECK(same_notes(without(roll.notes, drag.index), others));

    // The picture has it in its new place and no longer in the old one.
    const Image after = draw_roll(roll.notes, roll.layout);
    const RollBox old_box = note_box(roll.layout, drag.from);
    const RollBox new_box = note_box(roll.layout, moved);
    CHECK(new_box.left == roll.layout.tick_x(552) && new_box.top == 221 && new_box.bottom == 240);
    CHECK(new_box.left <= 770 && 770 < new_box.right);
    CHECK(holds_a_note(after, new_box));
    CHECK(count_note_pixels(after) - count_note_pixels(before) == area(new_box) - area(old_box));
    long changed = 0;
    for (std::size_t i = 0; i < after.pixels.size(); ++i) {
        if (after.pixels[i] != before.pixels[i]) ++changed;
    }
    CHECK(changed == area(old_box) + area(new_box));
    CHECK(after.pixels == draw_roll([&] {
              std::vector<TuneNote> expected = scale();
              expected.insert(expected.begin() + 6, moved);
              return expected;
          }(), roll.layout).pixels);

    // Moving on inside the same sixteenth and row changes nothing.
    CHECK(!drag_note_to(roll.layout, roll.notes, drag, 775, 235));
    CHECK(!drag_note_to(roll.layout, roll.notes, drag, 770, 230));
    CHECK(same_note(roll.notes[drag.index], moved));

    // All along the way the note is under the pointer and only ever a whole
    // number of sixteenths and rows from where it began.
    bool follows = true;
    for (int step = 0; step <= 400; ++step) {
        const int x = 705 - step / 2;
        const int y = 150 + step;
        drag_note_to(roll.layout, roll.notes, drag, x, y);
        const TuneNote& now = roll.notes[drag.index];
        const RollBox box = note_box(roll.layout, now);
        if (x < box.left || x >= box.right || roll.layout.note_at(y) != now.pitch) follows = false;
        if ((now.start - 504) % 24 != 0 || now.length != 24 || now.velocity != 0.8) follows = false;
        if (!sorted(roll.notes) || !same_notes(without(roll.notes, drag.index), others)) follows = false;
    }
    CHECK(follows);
    // 200 pixels left of 705, across seven lines, and 400 down from 150:
    // tick 336, and 20 rows under D5.
    CHECK(same_note(roll.notes[drag.index], {336, 24, note_number("F#3"), 0.8, 0}));
    // It went past the notes on ticks 480 and 384 on the way.
    CHECK(drag.index == 4);

    // Back where it was picked up, everything is as it was.
    CHECK(drag_note_to(roll.layout, roll.notes, drag, 705, 150));
    CHECK(drag.index == 6);
    CHECK(draw_roll(roll.notes, roll.layout).pixels == before.pixels);
}

void test_a_dragged_note_stops_at_the_edges() {
    ScaleWithD5 roll = scale_with_d5();
    RollDrag drag;
    CHECK(pick_up_note(roll.layout, roll.notes, 705, 150, drag));
    const int top = note_number("A5");
    const int bottom = note_number("D3");

    // Pointers far outside the picture: the corners of the grid, with the
    // end of the note at the end of the loop on the right.
    CHECK(drag_note_to(roll.layout, roll.notes, drag, -3000, -3000));
    CHECK(same_note(roll.notes[drag.index], {0, 24, top, 0.8, 0}));
    CHECK(drag.index == 1);  // after the C4 on tick 0
    CHECK(drag_note_to(roll.layout, roll.notes, drag, 5000, 5000));
    CHECK(same_note(roll.notes[drag.index], {744, 24, bottom, 0.8, 0}));
    CHECK(drag.index == 8);
    CHECK(drag_note_to(roll.layout, roll.notes, drag, 30, 639));
    CHECK(same_note(roll.notes[drag.index], {0, 24, bottom, 0.8, 0}));
    CHECK(drag_note_to(roll.layout, roll.notes, drag, kWidth - 1, 0));
    CHECK(same_note(roll.notes[drag.index], {744, 24, top, 0.8, 0}));
    CHECK(sorted(roll.notes));
    CHECK(roll.notes.size() == 9);

    // A note a beat long picked up by its last sixteenth stops with its
    // start at the start of the loop and its end at the end of it, although
    // the pointer could go further.
    std::vector<TuneNote> notes = scale();
    const RollLayout layout = fit_roll(notes, kTwoBars, kWidth, kHeight);
    CHECK(pick_up_note(layout, notes, layout.tick_x(384 + 80), 290, drag));  // the G4 on tick 384
    CHECK(drag_note_to(layout, notes, drag, kRollKeysWidth, 290));
    CHECK(same_note(notes[drag.index], {0, 96, note_number("G4"), 0.5, 0}));
    CHECK(drag_note_to(layout, notes, drag, kWidth - 1, 290));
    CHECK(same_note(notes[drag.index], {672, 96, note_number("G4"), 0.5, 0}));
    // One sixteenth at a time on the way: picked up in the fourth sixteenth
    // of the note, it starts three sixteenths before the pointer's.
    CHECK(drag_note_to(layout, notes, drag, layout.tick_x(240) + 3, 290));
    CHECK(notes[drag.index].start == 240 - 72);

    // A note that is not on the grid keeps its distance from it: a triplet
    // on tick 32 goes no further left than tick 8 and no further right than
    // tick 728, where it ends 8 ticks before the loop does.
    std::vector<TuneNote> triplets = {note(32, 32, "C4"), note(64, 32, "E4")};
    const RollLayout triplet_layout = fit_roll(triplets, kTwoBars, kWidth, kHeight);
    const int c4_y = triplet_layout.note_y(note_number("C4")) + 5;
    CHECK(pick_up_note(triplet_layout, triplets, triplet_layout.tick_x(40), c4_y, drag));
    CHECK(drag_note_to(triplet_layout, triplets, drag, triplet_layout.tick_x(200), c4_y));
    CHECK(same_note(triplets[drag.index], {32 + 168, 32, note_number("C4"), 0.5, 0}));
    CHECK(drag_note_to(triplet_layout, triplets, drag, -100, c4_y));
    CHECK(same_note(triplets[drag.index], {8, 32, note_number("C4"), 0.5, 0}));
    CHECK(drag_note_to(triplet_layout, triplets, drag, 5000, c4_y));
    CHECK(same_note(triplets[drag.index], {728, 32, note_number("C4"), 0.5, 0}));

    // A note written to last beyond the end of the loop moves up, down and
    // to the left with the length it was written with, and not to the right.
    for (int length : {200, 1000000000}) {
        std::vector<TuneNote> cut = {note(0, 96, "C4"), note(672, length, "E4")};
        cut[1].line = 7;
        const RollLayout cut_layout = fit_roll(cut, kTwoBars, kWidth, kHeight);
        const int e4_y = cut_layout.note_y(note_number("E4")) + 5;
        CHECK(pick_up_note(cut_layout, cut, cut_layout.tick_x(700), e4_y, drag));
        CHECK(!drag_note_to(cut_layout, cut, drag, kWidth - 1, e4_y));
        CHECK(drag_note_to(cut_layout, cut, drag, kWidth - 1, e4_y - 40));
        CHECK(same_note(cut[drag.index], {672, length, note_number("F#4"), 0.5, 0}));
        CHECK(drag_note_to(cut_layout, cut, drag, cut_layout.tick_x(700 - 48), e4_y + 20));
        CHECK(same_note(cut[drag.index], {624, length, note_number("D#4"), 0.5, 0}));
        // It is still the note of the line of the file it was read from.
        CHECK(cut[drag.index].line == 7);
    }

    // In a roll that stops at C0 above the bottom of the picture, the lowest
    // row is C0's.
    std::vector<TuneNote> all = {note(0, 96, "C0"), note(0, 96, "B9")};
    const RollLayout all_layout = fit_roll(all, kTwoBars, kWidth, kHeight);
    CHECK(pick_up_note(all_layout, all, 100, 2, drag));
    CHECK(drag_note_to(all_layout, all, drag, 100, 639));
    CHECK(same_note(all[drag.index], {0, 96, kLowestNote, 0.5, 0}));
    CHECK(all.size() == 2);
}

void test_a_note_dragged_onto_another_leaves_it_alone() {
    // The D5 put down on the A4 of the scale, a beat long from tick 480: both
    // are still there, and either can be picked up again.
    ScaleWithD5 roll = scale_with_d5();
    RollDrag drag;
    CHECK(pick_up_note(roll.layout, roll.notes, 705, 150, drag));
    CHECK(drag_note_to(roll.layout, roll.notes, drag, 705, 250));
    CHECK(same_note(roll.notes[drag.index], {504, 24, note_number("A4"), 0.8, 0}));
    CHECK(roll.notes.size() == 9);
    CHECK(same_notes(without(roll.notes, drag.index), scale()));
    RollDrag again;
    CHECK(pick_up_note(roll.layout, roll.notes, 705, 250, again));
    CHECK(same_note(again.from, {504, 24, note_number("A4"), 0.8, 0}));
    CHECK(pick_up_note(roll.layout, roll.notes, 740, 250, again));
    CHECK(same_note(again.from, {480, 96, note_number("A4"), 0.5, 0}));

    // Exactly onto a note like itself: it goes after it in the list, and
    // the two are both kept.
    std::vector<TuneNote> twins = {note(0, 24, "C4"), note(48, 24, "E4")};
    const RollLayout layout = fit_roll(twins, kTwoBars, kWidth, kHeight);
    CHECK(pick_up_note(layout, twins, layout.tick_x(50), layout.note_y(note_number("E4")) + 5, drag));
    CHECK(drag_note_to(layout, twins, drag, layout.tick_x(2), layout.note_y(note_number("C4")) + 5));
    CHECK(twins.size() == 2);
    CHECK(drag.index == 1);
    CHECK(same_note(twins[0], twins[1]));
}

// The scale with an A#4 a sixteenth long on tick 552, where the D5 was
// dragged to, and a layout fitted to the scale alone.
ScaleWithD5 scale_with_a_sharp() {
    ScaleWithD5 roll;
    roll.notes = scale();
    roll.layout = fit_roll(roll.notes, kTwoBars, kWidth, kHeight);
    roll.notes.insert(roll.notes.begin() + 6, {552, 24, note_number("A#4"), 0.8, 0});
    CHECK(sorted(roll.notes));
    return roll;
}

void test_a_note_is_picked_up_by_its_end_or_by_the_rest_of_it() {
    // The A#4 covers columns 752 to 781: its last six are its end.
    const ScaleWithD5 roll = scale_with_a_sharp();
    const RollBox box = note_box(roll.layout, roll.notes[6]);
    CHECK(box.left == 752 && box.right == 782);
    RollDrag drag;
    for (int x = box.left; x < box.right; ++x) {
        for (int y : {box.top - 1, box.top, box.bottom - 1}) {
            drag = RollDrag{};
            CHECK(pick_up_note(roll.layout, roll.notes, x, y, drag));
            CHECK(drag.index == 6);
            CHECK(drag.stretching == (x >= 776));
        }
    }
    // The same six of a note a beat long, and of one that ends with the loop.
    const RollBox a4 = note_box(roll.layout, roll.notes[5]);
    CHECK(pick_up_note(roll.layout, roll.notes, a4.right - 6, 250, drag) && drag.stretching);
    CHECK(pick_up_note(roll.layout, roll.notes, a4.right - 7, 250, drag) && !drag.stretching);
    CHECK(pick_up_note(roll.layout, roll.notes, kWidth - 6, 190, drag) && drag.stretching);
    CHECK(pick_up_note(roll.layout, roll.notes, kWidth - 7, 190, drag) && !drag.stretching);
    // Just past the end of a note there is no note to pick up.
    CHECK(!pick_up_note(roll.layout, roll.notes, box.right, 230, drag));

    // Of a narrow note it is the right half, so that it can still be moved:
    // in a loop of 16 bars a sixteenth is 4 pixels wide, and in the longest
    // loop it is drawn 2 wide.
    const int sixteen_bars = 16 * kBeatsPerBar * kTicksPerBeat;
    const std::vector<TuneNote> narrow = {note(240, 24, "C4"), note(432, 48, "E4")};
    const RollLayout narrow_layout = fit_roll(narrow, sixteen_bars, kWidth, kHeight);
    const RollBox four = note_box(narrow_layout, narrow[0]);
    CHECK(four.right - four.left == 4);
    const int c4_y = narrow_layout.note_y(note_number("C4")) + 5;
    for (int x = four.left; x < four.right; ++x) {
        CHECK(pick_up_note(narrow_layout, narrow, x, c4_y, drag));
        CHECK(drag.stretching == (x >= four.left + 2));
    }
    const RollBox eight = note_box(narrow_layout, narrow[1]);
    CHECK(eight.right - eight.left == 8);
    const int e4_y = narrow_layout.note_y(note_number("E4")) + 5;
    for (int x = eight.left; x < eight.right; ++x) {
        CHECK(pick_up_note(narrow_layout, narrow, x, e4_y, drag));
        CHECK(drag.stretching == (x >= eight.left + 4));
    }
    const int longest = kMaxBars * kBeatsPerBar * kTicksPerBeat;
    const std::vector<TuneNote> thin = {note(12000, 24, "C4")};
    const RollLayout thin_layout = fit_roll(thin, longest, kWidth, kHeight);
    const RollBox two = note_box(thin_layout, thin[0]);
    CHECK(two.right - two.left == 2);
    CHECK(pick_up_note(thin_layout, thin, two.left, 300, drag) && !drag.stretching);
    CHECK(pick_up_note(thin_layout, thin, two.left + 1, 300, drag) && drag.stretching);
}

void test_a_note_stretched_by_its_end_follows_the_pointer() {
    ScaleWithD5 roll = scale_with_a_sharp();
    const std::vector<TuneNote> others = without(roll.notes, 6);
    const Image before = draw_roll(roll.notes, roll.layout);
    const RollBox old_box = note_box(roll.layout, roll.notes[6]);

    // The A#4 on tick 552 picked up at 779, 230, in its last sixteenth, and
    // pulled to 870, 232: 91 pixels to the right, across three of the lines
    // 30.25 pixels apart. It is then four sixteenths long, to tick 648.
    RollDrag drag;
    CHECK(pick_up_note(roll.layout, roll.notes, 779, 230, drag));
    CHECK(drag.stretching);
    CHECK(drag_note_to(roll.layout, roll.notes, drag, 870, 232));
    const TuneNote stretched = {552, 96, note_number("A#4"), 0.8, 0};
    CHECK(drag.index == 6);
    CHECK(same_note(roll.notes[6], stretched));
    CHECK(same_note(drag.from, {552, 24, note_number("A#4"), 0.8, 0}));
    CHECK(roll.notes.size() == 9);
    CHECK(same_notes(without(roll.notes, 6), others));

    // The picture has the longer note, with the pointer in its last
    // sixteenth, and has changed nowhere else.
    const Image after = draw_roll(roll.notes, roll.layout);
    const RollBox new_box = note_box(roll.layout, stretched);
    CHECK(new_box.left == 752 && new_box.right == roll.layout.tick_x(648) && new_box.right == 873);
    CHECK(new_box.top == old_box.top && new_box.bottom == old_box.bottom);
    CHECK(roll.layout.tick_x(624) <= 870 && 870 < new_box.right);
    CHECK(holds_a_note(after, new_box));
    bool only_there = true;
    for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kWidth; ++x) {
            const bool in_box = x >= old_box.right - 1 && x < new_box.right && y >= new_box.top && y < new_box.bottom;
            if (!in_box && after.at(x, y) != before.at(x, y)) only_there = false;
        }
    }
    CHECK(only_there);

    // The row the pointer is in does not matter, nor where it is inside a
    // sixteenth.
    CHECK(!drag_note_to(roll.layout, roll.notes, drag, 870, 600));
    CHECK(!drag_note_to(roll.layout, roll.notes, drag, 870, -50));
    CHECK(!drag_note_to(roll.layout, roll.notes, drag, roll.layout.tick_x(624), 232));
    CHECK(!drag_note_to(roll.layout, roll.notes, drag, roll.layout.tick_x(648) - 1, 232));
    CHECK(drag_note_to(roll.layout, roll.notes, drag, roll.layout.tick_x(648), 232));
    CHECK(roll.notes[6].length == 120);
    CHECK(drag_note_to(roll.layout, roll.notes, drag, roll.layout.tick_x(624) - 1, 232));
    CHECK(roll.notes[6].length == 72);

    // All along the way, right and then left, the note begins where it did,
    // is a whole number of sixteenths long, at least one, and ends in the
    // loop; and until it stops at either the pointer is in its last
    // sixteenth.
    bool follows = true;
    for (int x = 779; x >= 500; --x) {
        drag_note_to(roll.layout, roll.notes, drag, x, 230);
        const TuneNote& now = roll.notes[6];
        if (now.start != 552 || now.pitch != note_number("A#4") || now.velocity != 0.8) follows = false;
        if (now.length % 24 != 0 || now.length < 24) follows = false;
    }
    CHECK(follows);
    CHECK(roll.notes[6].length == 24);
    for (int x = 500; x < kWidth + 200; ++x) {
        drag_note_to(roll.layout, roll.notes, drag, x, 230);
        const TuneNote& now = roll.notes[6];
        if (now.start != 552 || now.length % 24 != 0 || now.length < 24 || now.start + now.length > kTwoBars) follows = false;
        const int end = now.start + now.length;
        if (x >= 779 && x < kWidth && (roll.layout.tick_at(x) < end - 24 || roll.layout.tick_at(x) >= end)) follows = false;
        if (!same_notes(without(roll.notes, 6), others)) follows = false;
    }
    CHECK(follows);
    // Far to the right it ends with the loop: nine sixteenths.
    CHECK(same_note(roll.notes[6], {552, 216, note_number("A#4"), 0.8, 0}));
    CHECK(note_box(roll.layout, roll.notes[6]).right == kWidth);

    // Back where it was picked up, everything is as it was.
    CHECK(drag_note_to(roll.layout, roll.notes, drag, 779, 230));
    CHECK(draw_roll(roll.notes, roll.layout).pixels == before.pixels);
}

void test_a_stretched_note_has_a_shortest_and_a_longest() {
    // A note a beat long, the A4 of the scale on tick 480, by its end: three
    // sixteenths can come off it, however far left the pointer goes, even
    // left of where the note begins.
    std::vector<TuneNote> notes = scale();
    const RollLayout layout = fit_roll(notes, kTwoBars, kWidth, kHeight);
    const RollBox a4 = note_box(layout, notes[5]);
    RollDrag drag;
    CHECK(pick_up_note(layout, notes, a4.right - 2, 250, drag));
    CHECK(drag.stretching);
    CHECK(drag_note_to(layout, notes, drag, a4.right - 2 - 31, 250));
    CHECK(same_note(notes[5], {480, 72, note_number("A4"), 0.5, 0}));
    CHECK(drag_note_to(layout, notes, drag, a4.left + 2, 250));
    CHECK(same_note(notes[5], {480, 24, note_number("A4"), 0.5, 0}));
    CHECK(!drag_note_to(layout, notes, drag, a4.left - 200, 250));
    CHECK(!drag_note_to(layout, notes, drag, -3000, 250));
    CHECK(same_note(notes[5], {480, 24, note_number("A4"), 0.5, 0}));
    CHECK(drag_note_to(layout, notes, drag, 5000, 250));
    CHECK(same_note(notes[5], {480, 288, note_number("A4"), 0.5, 0}));
    CHECK(sorted(notes));
    CHECK(same_notes(without(notes, 5), without(scale(), 5)));

    // A note whose length is not a whole number of sixteenths keeps what is
    // over: a triplet of 32 ticks on tick 32 gets no shorter than 8 and no
    // longer than 728, which ends 8 ticks before the loop does. One of 12
    // ticks gets no shorter at all.
    std::vector<TuneNote> odd = {note(32, 32, "C4"), note(96, 12, "E4")};
    odd[0].line = 9;
    const RollLayout odd_layout = fit_roll(odd, kTwoBars, kWidth, kHeight);
    const int c4_y = odd_layout.note_y(note_number("C4")) + 5;
    const int e4_y = odd_layout.note_y(note_number("E4")) + 5;
    CHECK(pick_up_note(odd_layout, odd, note_box(odd_layout, odd[0]).right - 1, c4_y, drag));
    CHECK(drag_note_to(odd_layout, odd, drag, odd_layout.tick_x(100), c4_y));
    CHECK(same_note(odd[0], {32, 32 + 48, note_number("C4"), 0.5, 0}));
    CHECK(drag_note_to(odd_layout, odd, drag, kRollKeysWidth, c4_y));
    CHECK(same_note(odd[0], {32, 8, note_number("C4"), 0.5, 0}));
    CHECK(drag_note_to(odd_layout, odd, drag, kWidth - 1, c4_y));
    CHECK(same_note(odd[0], {32, 728, note_number("C4"), 0.5, 0}));
    // It is still the note of the line of the file it was read from.
    CHECK(odd[0].line == 9);
    CHECK(pick_up_note(odd_layout, odd, note_box(odd_layout, odd[1]).right - 1, e4_y, drag));
    CHECK(drag.stretching);
    CHECK(!drag_note_to(odd_layout, odd, drag, kRollKeysWidth, e4_y));
    CHECK(drag_note_to(odd_layout, odd, drag, odd_layout.tick_x(150), e4_y));
    CHECK(same_note(odd[1], {96, 12 + 48, note_number("E4"), 0.5, 0}));

    // A note written to last beyond the end of the loop is stretched from
    // the length it has in the loop, 96 ticks here. It gets no longer, and
    // has the length it was written with again when the pointer is back.
    for (int length : {200, 1000000000}) {
        std::vector<TuneNote> cut = {note(0, 96, "C4"), note(672, length, "E4")};
        const RollLayout cut_layout = fit_roll(cut, kTwoBars, kWidth, kHeight);
        const int y = cut_layout.note_y(note_number("E4")) + 5;
        CHECK(pick_up_note(cut_layout, cut, kWidth - 1, y, drag));
        CHECK(drag.stretching);
        CHECK(!drag_note_to(cut_layout, cut, drag, kWidth - 1, y));
        CHECK(!drag_note_to(cut_layout, cut, drag, 5000, y));
        CHECK(cut[1].length == length);
        CHECK(drag_note_to(cut_layout, cut, drag, kWidth - 1 - 61, y));
        CHECK(same_note(cut[1], {672, 48, note_number("E4"), 0.5, 0}));
        CHECK(drag_note_to(cut_layout, cut, drag, kRollKeysWidth, y));
        CHECK(same_note(cut[1], {672, 24, note_number("E4"), 0.5, 0}));
        CHECK(drag_note_to(cut_layout, cut, drag, kWidth - 3, y));
        CHECK(cut[1].length == length);
    }

    // In a loop of 16 bars a sixteenth is under 4 pixels wide, so the six
    // columns of an end reach back into the sixteenth before the last. A
    // note picked up there still ends no later than the loop does.
    const int sixteen_bars = 16 * kBeatsPerBar * kTicksPerBeat;
    std::vector<TuneNote> dense = {note(0, 96, "C4")};
    const RollLayout dense_layout = fit_roll(dense, sixteen_bars, kWidth, kHeight);
    const RollBox dense_box = note_box(dense_layout, dense[0]);
    CHECK(pick_up_note(dense_layout, dense, dense_box.right - 6, 300, drag));
    CHECK(drag.stretching);
    CHECK(drag.step == 2);
    CHECK(drag_note_to(dense_layout, dense, drag, kWidth - 1, 300));
    CHECK(dense[0].length == sixteen_bars);

    // Stretched over a later note of its pitch, it leaves that note alone.
    std::vector<TuneNote> pair = {note(0, 24, "C4"), note(96, 96, "C4"), note(96, 96, "E4")};
    const RollLayout pair_layout = fit_roll(pair, kTwoBars, kWidth, kHeight);
    const int pair_y = pair_layout.note_y(note_number("C4")) + 5;
    CHECK(pick_up_note(pair_layout, pair, note_box(pair_layout, pair[0]).right - 1, pair_y, drag));
    CHECK(drag_note_to(pair_layout, pair, drag, pair_layout.tick_x(300), pair_y));
    CHECK(same_note(pair[0], {0, 312, note_number("C4"), 0.5, 0}));
    CHECK(same_note(pair[1], {96, 96, note_number("C4"), 0.5, 0}));
    CHECK(pair.size() == 3 && sorted(pair));
}

void test_a_note_is_deleted_by_any_pixel_of_it() {
    // The scale with the A#4 a beat long on tick 552 that the click, the
    // drag and the pull leave: columns 752 to 872 of lines 220 to 239.
    ScaleWithD5 roll = scale_with_a_sharp();
    roll.notes[6].length = 96;
    const RollBox box = note_box(roll.layout, roll.notes[6]);
    CHECK(box.left == 752 && box.right == 873 && box.top == 221 && box.bottom == 240);
    const Image scale_picture = draw_roll(scale(), roll.layout);

    // From any pixel of it, the line along the top of its row and its edge
    // included, it is that note that goes and the scale that is left.
    bool each_deletes_it = true;
    for (int x = box.left; x < box.right; ++x) {
        for (int y = box.top - 1; y < box.bottom; ++y) {
            std::vector<TuneNote> notes = roll.notes;
            TuneNote deleted;
            if (!delete_note_at(roll.layout, notes, x, y, deleted)) each_deletes_it = false;
            if (!same_note(deleted, {552, 96, note_number("A#4"), 0.8, 0})) each_deletes_it = false;
            if (!same_notes(notes, scale())) each_deletes_it = false;
        }
    }
    CHECK(each_deletes_it);
    std::vector<TuneNote> notes = roll.notes;
    TuneNote deleted;
    CHECK(delete_note_at(roll.layout, notes, 800, 230, deleted));
    CHECK(notes.size() == 8);
    CHECK(sorted(notes));
    // The picture is then the picture of the scale.
    CHECK(draw_roll(roll.notes, roll.layout).pixels != scale_picture.pixels);
    CHECK(draw_roll(notes, roll.layout).pixels == scale_picture.pixels);

    // A pixel beside it, above or below it, on the keyboard or outside the
    // picture deletes nothing.
    for (const auto& [x, y] : {std::pair{box.left - 1, 230}, std::pair{box.right, 230}, std::pair{760, box.top - 2},
                               std::pair{880, box.bottom}, std::pair{30, 230}, std::pair{-1, 230},
                               std::pair{800, -1}, std::pair{kWidth, 230}, std::pair{800, kHeight}}) {
        std::vector<TuneNote> same = roll.notes;
        deleted = TuneNote{};
        deleted.pitch = -1;
        CHECK(!delete_note_at(roll.layout, same, x, y, deleted));
        CHECK(deleted.pitch == -1);
        CHECK(same_notes(same, roll.notes));
    }

    // In the row above it, one line higher than its own, it is the B4 of the
    // scale that goes.
    notes = roll.notes;
    CHECK(delete_note_at(roll.layout, notes, 800, box.top - 2, deleted));
    CHECK(same_note(deleted, {576, 96, note_number("B4"), 0.5, 0}));
    CHECK(same_note(notes[6], roll.notes[6]));

    // The first and the last note of the list, and then every other one:
    // an empty list is left, with nothing more to delete.
    notes = roll.notes;
    CHECK(delete_note_at(roll.layout, notes, 60, 430, deleted));
    CHECK(same_note(deleted, {0, 96, note_number("C4"), 0.5, 0}));
    CHECK(delete_note_at(roll.layout, notes, kWidth - 1, 190, deleted));
    CHECK(same_note(deleted, {672, 96, note_number("C5"), 0.5, 0}));
    CHECK(same_notes(notes, std::vector<TuneNote>(roll.notes.begin() + 1, roll.notes.end() - 1)));
    while (!notes.empty()) {
        const RollBox next = note_box(roll.layout, notes.front());
        const std::size_t before = notes.size();
        CHECK(delete_note_at(roll.layout, notes, next.left, next.top, deleted));
        if (notes.size() != before - 1) break;
    }
    CHECK(notes.empty());
    CHECK(!delete_note_at(roll.layout, notes, 800, 230, deleted));
    CHECK(count_note_pixels(draw_roll(notes, roll.layout)) == 0);

    // Where notes lie over each other it is the one drawn on top that goes,
    // the later in the list, and then the one under it.
    std::vector<TuneNote> two = {note(0, 192, "C4"), note(96, 48, "C4"), note(96, 96, "E4")};
    two[1].velocity = 0.25;
    const RollLayout layout = fit_roll(two, kTwoBars, kWidth, kHeight);
    const int c4_y = layout.note_y(note_number("C4")) + 10;
    CHECK(delete_note_at(layout, two, layout.tick_x(96) + 5, c4_y, deleted));
    CHECK(same_note(deleted, {96, 48, note_number("C4"), 0.25, 0}));
    CHECK(two.size() == 2 && two[0].length == 192 && two[1].pitch == note_number("E4"));
    CHECK(delete_note_at(layout, two, layout.tick_x(96) + 5, c4_y, deleted));
    CHECK(same_note(deleted, {0, 192, note_number("C4"), 0.5, 0}));
    CHECK(two.size() == 1);
    CHECK(!delete_note_at(layout, two, layout.tick_x(96) + 5, c4_y, deleted));

    // Of two notes that are the same, one goes at a time.
    std::vector<TuneNote> twins = {note(0, 24, "C4"), note(0, 24, "C4"), note(48, 24, "E4")};
    const RollLayout twin_layout = fit_roll(twins, kTwoBars, kWidth, kHeight);
    const int twin_y = twin_layout.note_y(note_number("C4")) + 10;
    CHECK(delete_note_at(twin_layout, twins, 60, twin_y, deleted));
    CHECK(twins.size() == 2 && same_note(twins[0], deleted));
    CHECK(delete_note_at(twin_layout, twins, 60, twin_y, deleted));
    CHECK(twins.size() == 1 && twins[0].pitch == note_number("E4"));
}

}  // namespace

int main() {
    test_the_loop_is_spread_over_the_width();
    test_the_rows_are_fitted_to_the_notes();
    test_each_note_is_drawn_in_its_place();
    test_a_note_past_the_end_of_the_loop_is_cut_off_there();
    test_a_short_note_in_a_long_loop_still_shows();
    test_lines_mark_bars_beats_and_sixteenths();
    test_rows_and_keyboard_follow_the_piano();
    test_a_pixel_knows_its_tick_and_its_note();
    test_a_click_on_the_grid_adds_a_note();
    test_a_click_elsewhere_adds_nothing();
    test_a_note_is_picked_up_by_any_pixel_of_it();
    test_a_dragged_note_follows_the_pointer();
    test_a_dragged_note_stops_at_the_edges();
    test_a_note_dragged_onto_another_leaves_it_alone();
    test_a_note_is_picked_up_by_its_end_or_by_the_rest_of_it();
    test_a_note_stretched_by_its_end_follows_the_pointer();
    test_a_stretched_note_has_a_shortest_and_a_longest();
    test_a_note_is_deleted_by_any_pixel_of_it();
    return check_result();
}
