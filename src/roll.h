#pragma once

#include "tune.h"

#include <cstdint>
#include <vector>

// A picture in memory: rows of pixels from the top, each 0xRRGGBB.
struct Image {
    int width = 0;
    int height = 0;
    std::vector<std::uint32_t> pixels;  // width * height of them

    std::uint32_t at(int x, int y) const { return pixels[static_cast<std::size_t>(y) * width + x]; }
};

// The colours of the piano roll.
constexpr std::uint32_t kRollNote = 0xF2A33A;         // the inside of a note
constexpr std::uint32_t kRollNoteEdge = 0x8A5412;     // the line round a note
constexpr std::uint32_t kRollWhiteRow = 0x2E3138;     // the row of a white key
constexpr std::uint32_t kRollBlackRow = 0x26292F;     // the row of a black key
constexpr std::uint32_t kRollRowLine = 0x202227;      // between two rows
constexpr std::uint32_t kRollOctaveLine = 0x606674;   // between a B and the C above it
constexpr std::uint32_t kRollSixteenthLine = 0x383C45;
constexpr std::uint32_t kRollBeatLine = 0x545A68;
constexpr std::uint32_t kRollBarLine = 0x8A90A0;
constexpr std::uint32_t kRollWhiteKey = 0xE6E6E6;
constexpr std::uint32_t kRollBlackKey = 0x1C1C1C;
constexpr std::uint32_t kRollKeyLine = 0x8C8C8C;      // between two white keys
constexpr std::uint32_t kRollMiddleC = 0xD0452F;      // the dot on the C4 key
constexpr std::uint32_t kRollEmpty = 0x17181B;        // below the lowest row, if rows run out

// The width of the keyboard down the left side of the roll, in pixels.
constexpr int kRollKeysWidth = 56;
// The tallest a row is drawn, however few rows the notes need.
constexpr int kRollMaxRowHeight = 20;
// The grid a click is snapped to, a sixteenth, which is also the length of
// the note it adds; and that note's velocity.
constexpr int kRollGridTicks = kTicksPerBeat / 4;
constexpr double kRollNewVelocity = 0.8;
// A note is picked up by its end, to be stretched, by the last pixels of it:
// this many, or the right half of a note under twice as wide.
constexpr int kRollEdgeWidth = 6;

// Where the piano roll puts things in a picture. Time runs to the right,
// with the whole loop spread over the width left of the keyboard. Pitch runs
// upward, one row to a semitone, and the rows start at the top edge.
struct RollLayout {
    int width = 0;   // of the whole picture
    int height = 0;
    int loop_ticks = 1;
    int top_note = 0;    // the note number of the top row
    // How many rows there are, each a semitone below the last. The lowest
    // may run off the bottom of the picture.
    int rows = 0;
    int row_height = 1;  // pixels

    // The column a tick begins at. The end of the loop is at `width`, one
    // past the last column.
    int tick_x(int tick) const;
    // The tick a column shows, from 0 to the last tick of the loop: the last
    // one that begins at or left of it, where several share the column.
    int tick_at(int x) const;
    // The top line of a note's row, which may lie outside the picture.
    int note_y(int note) const;
    // The note whose row a line of pixels is in, which may be a note
    // without a row.
    int note_at(int y) const;
    // Whether the note has a row.
    bool shows(int note) const { return note <= top_note && note > top_note - rows; }
};

// A rectangle of pixels: `left` and `top` are inside it, `right` and `bottom`
// are one past it.
struct RollBox {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
};

// A layout for a picture of the given size that shows all the notes, if it
// is tall enough to give each a row: the rows are as tall as will fit them
// with two spare rows above and below, up to kRollMaxRowHeight, and the
// notes sit in the middle. Without notes it is middle C's octave that sits
// there. No row is given to a note below C0 or above B9.
RollLayout fit_roll(const std::vector<TuneNote>& notes, int loop_ticks, int width, int height);

// The pixels a note covers: from its start to the end of its length, or to
// the end of the loop if it is written to last beyond it, and its row less
// the line along the top of the row. It is at least two pixels wide.
RollBox note_box(const RollLayout& layout, const TuneNote& note);

// A click on the pixel at `x`, `y` of the picture. On an empty place of the
// grid it adds a note to `notes`, puts a copy in `added` and returns true.
// The note is in the row that was clicked, begins on the sixteenth the click
// fell in and lasts that sixteenth, at kRollNewVelocity. `notes` must be
// sorted by start, then pitch, and stays so.
//
// A click on a note already there, on the keyboard, or outside the rows
// changes nothing and returns false.
bool add_note_at(const RollLayout& layout, std::vector<TuneNote>& notes, int x, int y, TuneNote& added);

// Deletes the note under the pixel at `x`, `y`, puts a copy in `deleted` and
// returns true. It is the note pick_up_note would pick up there: where notes
// lie over each other, the one drawn on top, and the others stay. Returns
// false and changes nothing if there is no note there.
bool delete_note_at(const RollLayout& layout, std::vector<TuneNote>& notes, int x, int y, TuneNote& deleted);

// A note that is being dragged.
struct RollDrag {
    std::size_t index = 0;    // where the note is in the list now
    TuneNote from;            // the note as it was when it was picked up
    int step = 0;             // the sixteenth of the loop it was picked up in
    bool stretching = false;  // picked up by its end, to change its length
};

// Picks up the note under the pixel at `x`, `y` to be dragged: a note is
// under a pixel of its row between its first and last column, the line along
// the top of the row included. Where notes lie over each other it is the one
// drawn on top, the later in the list. Returns false if there is none.
//
// A note picked up by its last kRollEdgeWidth columns is stretched by the
// drag, and one picked up anywhere else is moved.
bool pick_up_note(const RollLayout& layout, const std::vector<TuneNote>& notes, int x, int y, RollDrag& drag);

// Makes the note that was picked up follow the pointer to the pixel at `x`,
// `y`, which may be outside the picture. Returns whether the note changed.
// `notes` stays sorted and `drag.index` follows the note. Other notes are
// left alone, also one it comes to lie on.
//
// A note that is moved goes into the row the pointer is in, and by as many
// sixteenths as the pointer has crossed since the note was picked up, so it
// keeps its length and whatever distance it had from the grid. It stops at
// the top and bottom rows, at the start of the loop, and where its end
// reaches the end of the loop; a note that already runs past the end of the
// loop does not move to the right at all.
//
// A note that is stretched keeps its start and its row, and its length
// changes by as many sixteenths as the pointer has crossed. It gets no
// shorter than a sixteenth, or than what is left of a note whose length is
// not a whole number of them, and its end goes no further than the end of
// the loop. A note written to last beyond the end of the loop is stretched
// from the length it has in the loop, and keeps the length it was written
// with only where the pointer has crossed nothing.
bool drag_note_to(const RollLayout& layout, std::vector<TuneNote>& notes, RollDrag& drag, int x, int y);

// Draws the roll: the keyboard, a row for each semitone, a line at each bar,
// each beat and each sixteenth where there is room for them, and the notes
// it is given. A note without a row is left out, and so is one that starts
// at or after the end of the loop.
Image draw_roll(const std::vector<TuneNote>& notes, const RollLayout& layout);
