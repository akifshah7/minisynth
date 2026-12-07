#include "roll.h"

#include "note.h"

#include <algorithm>

namespace {

// Rows the layout keeps free above the highest note and below the lowest.
constexpr int kSpareRows = 2;
// The narrowest a note is drawn, so that a short one in a long loop shows.
constexpr int kMinNoteWidth = 2;
// The black keys reach this far across the keyboard.
constexpr int kBlackKeyWidth = kRollKeysWidth * 5 / 8;
// How far apart, in pixels, the lines of a kind must be to be drawn.
constexpr double kMinSixteenthWidth = 8.0;
constexpr double kMinBeatWidth = 4.0;

constexpr int kSixteenthTicks = kRollGridTicks;
constexpr int kBarTicks = kTicksPerBeat * kBeatsPerBar;

bool is_black_key(int note) {
    switch (note % 12) {
        case 1: case 3: case 6: case 8: case 10: return true;
        default: return false;
    }
}

// Whether a row has a line along its top. A row under 3 pixels has no room.
bool has_row_line(const RollLayout& layout) {
    return layout.row_height >= 3;
}

// Fills the part of the box that lies inside the picture.
void fill(Image& image, RollBox box, std::uint32_t colour) {
    box.left = std::max(box.left, 0);
    box.top = std::max(box.top, 0);
    box.right = std::min(box.right, image.width);
    box.bottom = std::min(box.bottom, image.height);
    for (int y = box.top; y < box.bottom; ++y) {
        const auto row = image.pixels.begin() + static_cast<std::ptrdiff_t>(y) * image.width;
        std::fill(row + box.left, row + box.right, colour);
    }
}

void draw_rows(Image& image, const RollLayout& layout) {
    for (int row = 0; row < layout.rows; ++row) {
        const int note = layout.top_note - row;
        const int y = row * layout.row_height;
        fill(image, {kRollKeysWidth, y, layout.width, y + layout.row_height},
             is_black_key(note) ? kRollBlackRow : kRollWhiteRow);
        if (has_row_line(layout)) {
            // A B has the C of the next octave above it.
            fill(image, {kRollKeysWidth, y, layout.width, y + 1},
                 note % 12 == 11 ? kRollOctaveLine : kRollRowLine);
        }
    }
}

void draw_time_lines(Image& image, const RollLayout& layout) {
    const double tick_width = static_cast<double>(layout.width - kRollKeysWidth) / layout.loop_ticks;
    const bool sixteenths = tick_width * kSixteenthTicks >= kMinSixteenthWidth;
    const bool beats = tick_width * kTicksPerBeat >= kMinBeatWidth;
    const int bottom = layout.rows * layout.row_height;
    for (int tick = 0; tick < layout.loop_ticks; tick += kSixteenthTicks) {
        std::uint32_t colour = kRollSixteenthLine;
        if (tick % kBarTicks == 0) {
            colour = kRollBarLine;
        } else if (tick % kTicksPerBeat == 0) {
            if (!beats) continue;
            colour = kRollBeatLine;
        } else if (!sixteenths) {
            continue;
        }
        const int x = layout.tick_x(tick);
        fill(image, {x, 0, x + 1, bottom}, colour);
    }
}

void draw_note(Image& image, const RollLayout& layout, const TuneNote& note) {
    if (!layout.shows(note.pitch) || note.start >= layout.loop_ticks) return;
    const RollBox box = note_box(layout, note);
    const bool room_for_edge = box.right - box.left >= 3 && box.bottom - box.top >= 3;
    if (!room_for_edge) {
        fill(image, box, kRollNote);
        return;
    }
    fill(image, box, kRollNoteEdge);
    fill(image, {box.left + 1, box.top + 1, box.right - 1, box.bottom - 1}, kRollNote);
}

void draw_keys(Image& image, const RollLayout& layout) {
    const int right = kRollKeysWidth - 1;  // the last column is the keyboard's edge
    for (int row = 0; row < layout.rows; ++row) {
        const int note = layout.top_note - row;
        const int y = row * layout.row_height;
        fill(image, {0, y, right, y + layout.row_height}, kRollWhiteKey);
        if (is_black_key(note)) {
            fill(image, {0, y, kBlackKeyWidth, y + layout.row_height}, kRollBlackKey);
            // The white keys on either side meet beyond the end of the black one.
            if (has_row_line(layout)) {
                const int middle = y + layout.row_height / 2;
                fill(image, {kBlackKeyWidth, middle, right, middle + 1}, kRollKeyLine);
            }
        } else if (has_row_line(layout) && (note % 12 == 11 || note % 12 == 4)) {
            // B and E have a white key straight above them.
            fill(image, {0, y, right, y + 1}, kRollKeyLine);
        }
    }
    fill(image, {right, 0, kRollKeysWidth, layout.rows * layout.row_height}, kRollBlackKey);

    // With no letters to name the octaves, a dot marks middle C.
    constexpr int kMiddleC = 60;
    if (layout.shows(kMiddleC) && layout.row_height >= 2) {
        const int size = std::min(6, std::max(2, layout.row_height - 2));
        const int top = layout.note_y(kMiddleC) + (layout.row_height - size + 1) / 2;
        const int left = right - 4 - size;
        fill(image, {left, top, left + size, top + size}, kRollMiddleC);
    }
}

constexpr std::size_t kNoNote = static_cast<std::size_t>(-1);

// The note under a pixel, the last in the list where there are several, or
// kNoNote.
std::size_t note_under(const RollLayout& layout, const std::vector<TuneNote>& notes, int x, int y) {
    if (x < kRollKeysWidth || x >= layout.width || y < 0 || y >= layout.height) return kNoNote;
    const int pitch = layout.note_at(y);
    if (!layout.shows(pitch)) return kNoNote;
    for (std::size_t i = notes.size(); i-- > 0;) {
        const TuneNote& note = notes[i];
        if (note.pitch != pitch || note.start >= layout.loop_ticks) continue;
        const RollBox box = note_box(layout, note);
        if (x >= box.left && x < box.right) return i;
    }
    return kNoNote;
}

// Puts a note into a list sorted by start, then pitch, after any equal to
// it, and returns where it went.
std::size_t insert_in_order(std::vector<TuneNote>& notes, const TuneNote& note) {
    const auto place = std::upper_bound(notes.begin(), notes.end(), note, [](const TuneNote& a, const TuneNote& b) {
        return a.start != b.start ? a.start < b.start : a.pitch < b.pitch;
    });
    return static_cast<std::size_t>(notes.insert(place, note) - notes.begin());
}

}  // namespace

int RollLayout::tick_x(int tick) const {
    const long long roll_width = width - kRollKeysWidth;
    return kRollKeysWidth + static_cast<int>((2LL * tick * roll_width + loop_ticks) / (2LL * loop_ticks));
}

int RollLayout::tick_at(int x) const {
    const long long roll_width = width - kRollKeysWidth;
    // Near enough, then stepped to the tick the drawing puts there.
    long long tick = (x - kRollKeysWidth) * static_cast<long long>(loop_ticks) / roll_width;
    tick = std::clamp<long long>(tick, 0, loop_ticks - 1);
    while (tick > 0 && tick_x(static_cast<int>(tick)) > x) --tick;
    while (tick < loop_ticks - 1 && tick_x(static_cast<int>(tick) + 1) <= x) ++tick;
    return static_cast<int>(tick);
}

int RollLayout::note_y(int note) const {
    return (top_note - note) * row_height;
}

int RollLayout::note_at(int y) const {
    // Rounded down, also above the top row.
    const int row = y >= 0 ? y / row_height : -((-y + row_height - 1) / row_height);
    return top_note - row;
}

RollLayout fit_roll(const std::vector<TuneNote>& notes, int loop_ticks, int width, int height) {
    constexpr int kAllRows = kHighestNote - kLowestNote + 1;
    int low = 60;
    int high = 71;
    if (!notes.empty()) {
        const auto [lowest, highest] = std::minmax_element(
            notes.begin(), notes.end(),
            [](const TuneNote& a, const TuneNote& b) { return a.pitch < b.pitch; });
        low = std::clamp(lowest->pitch, kLowestNote, kHighestNote);
        high = std::clamp(highest->pitch, kLowestNote, kHighestNote);
    }
    const int span = high - low + 1;

    RollLayout layout;
    layout.width = width;
    layout.height = height;
    layout.loop_ticks = std::max(loop_ticks, 1);
    layout.row_height = std::clamp(height / (span + 2 * kSpareRows), 1, kRollMaxRowHeight);
    // The rows that fit whole are shared out above and below the notes, as
    // far as the range of note names allows.
    const int whole = std::min(height / layout.row_height, kAllRows);
    layout.top_note = high + (whole - span) / 2;
    layout.top_note = std::min(layout.top_note, kHighestNote);
    layout.top_note = std::max(layout.top_note, kLowestNote + whole - 1);
    // What height is left under them shows the top of one more row.
    const int begun = (height + layout.row_height - 1) / layout.row_height;
    layout.rows = std::min(begun, layout.top_note - kLowestNote + 1);
    return layout;
}

RollBox note_box(const RollLayout& layout, const TuneNote& note) {
    // Compared this way round because a length can be too large to add to
    // the start.
    const bool past_loop = note.length > layout.loop_ticks - note.start;
    RollBox box;
    box.left = layout.tick_x(note.start);
    box.right = past_loop ? layout.width : layout.tick_x(note.start + note.length);
    if (box.right - box.left < kMinNoteWidth) {
        box.right = std::min(box.left + kMinNoteWidth, layout.width);
        box.left = box.right - kMinNoteWidth;
    }
    box.top = layout.note_y(note.pitch) + (has_row_line(layout) ? 1 : 0);
    box.bottom = layout.note_y(note.pitch) + layout.row_height;
    return box;
}

bool add_note_at(const RollLayout& layout, std::vector<TuneNote>& notes, int x, int y, TuneNote& added) {
    if (x < kRollKeysWidth || x >= layout.width || y < 0 || y >= layout.height) return false;
    const int pitch = layout.note_at(y);
    if (!layout.shows(pitch)) return false;
    // A note already under the click is there to be dragged.
    if (note_under(layout, notes, x, y) != kNoNote) return false;

    TuneNote note;
    note.start = layout.tick_at(x) / kRollGridTicks * kRollGridTicks;
    note.length = kRollGridTicks;
    note.pitch = pitch;
    note.velocity = kRollNewVelocity;
    insert_in_order(notes, note);
    added = note;
    return true;
}

bool delete_note_at(const RollLayout& layout, std::vector<TuneNote>& notes, int x, int y, TuneNote& deleted) {
    const std::size_t index = note_under(layout, notes, x, y);
    if (index == kNoNote) return false;
    deleted = notes[index];
    notes.erase(notes.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

bool pick_up_note(const RollLayout& layout, const std::vector<TuneNote>& notes, int x, int y, RollDrag& drag) {
    const std::size_t index = note_under(layout, notes, x, y);
    if (index == kNoNote) return false;
    drag.index = index;
    drag.from = notes[index];
    drag.step = layout.tick_at(x) / kRollGridTicks;
    const RollBox box = note_box(layout, notes[index]);
    drag.stretching = x >= box.right - std::min(kRollEdgeWidth, (box.right - box.left) / 2);
    return true;
}

bool drag_note_to(const RollLayout& layout, std::vector<TuneNote>& notes, RollDrag& drag, int x, int y) {
    const TuneNote& from = drag.from;
    // The sixteenths the pointer has crossed; tick_at takes a pointer left
    // or right of the grid as on its edge.
    const int crossed = layout.tick_at(x) / kRollGridTicks - drag.step;
    // Compared this way round because a length can be too large to add to
    // the start.
    const bool past_loop = from.length > layout.loop_ticks - from.start;
    const int length = past_loop ? layout.loop_ticks - from.start : from.length;
    const int room_after = (layout.loop_ticks - from.start - length) / kRollGridTicks;

    if (drag.stretching) {
        const int steps = std::clamp(crossed, -((length - 1) / kRollGridTicks), room_after);
        const int stretched = steps == 0 ? from.length : length + steps * kRollGridTicks;
        if (stretched == notes[drag.index].length) return false;
        notes[drag.index].length = stretched;
        return true;
    }

    // A pointer above or below the rows counts as in the nearest of them.
    const int last_line = std::min(layout.height, layout.rows * layout.row_height) - 1;
    y = std::clamp(y, 0, last_line);

    TuneNote to = from;
    to.start = from.start + std::clamp(crossed, -(from.start / kRollGridTicks), room_after) * kRollGridTicks;
    to.pitch = layout.note_at(y);
    if (to.start == notes[drag.index].start && to.pitch == notes[drag.index].pitch) return false;

    notes.erase(notes.begin() + static_cast<std::ptrdiff_t>(drag.index));
    drag.index = insert_in_order(notes, to);
    return true;
}

Image draw_roll(const std::vector<TuneNote>& notes, const RollLayout& layout) {
    Image image;
    image.width = layout.width;
    image.height = layout.height;
    image.pixels.assign(static_cast<std::size_t>(layout.width) * layout.height, kRollEmpty);

    draw_rows(image, layout);
    draw_time_lines(image, layout);
    for (const TuneNote& note : notes) draw_note(image, layout, note);
    draw_keys(image, layout);
    return image;
}
