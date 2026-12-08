#pragma once

#include "tune.h"

#include <cstddef>
#include <functional>
#include <string>

// The size of the window, in pixels. It cannot be resized.
constexpr int kWindowWidth = 1024;
constexpr int kWindowHeight = 640;

// What the window puts at the end of its title while it has changes that
// are not saved.
constexpr const char* kUnsavedMark = " *";

// What a window tells whoever opened it. Any of them may be left empty.
struct WindowEvents {
    std::function<void()> opened;                          // the window is up
    std::function<void(const TuneNote& note)> note_added;  // a click added this note
    // A drag has ended with this note somewhere else than it began, or with
    // another length.
    std::function<void(const TuneNote& from, const TuneNote& to)> note_moved;
    std::function<void(const TuneNote& from, const TuneNote& to)> note_stretched;
    // A right click deleted this note, which leaves so many notes.
    std::function<void(const TuneNote& note, std::size_t notes_left)> note_deleted;
    // Ctrl+S was pressed: this is the tune as the window has it now, to be
    // saved. The window writes no file itself. Returns whether the tune was
    // saved; the window then counts these notes as the saved ones.
    std::function<bool(const Tune& tune)> save_asked;
    // The window has been redrawn since it opened: it shows the notes as
    // they are now. The four above are told first, when the mouse does it.
    std::function<void()> redrawn;
};

// Opens a window with the notes of the tune's first instrument drawn as a
// piano roll, and returns true once the window has been closed, by its
// close button or the Escape key. Returns false with the reason in `error`
// if no window could be opened. The notes of any other instrument are not
// shown.
//
// Pressing the left mouse button on an empty place of the grid adds a note
// there, as add_note_at in roll.h describes. Pressing it on a note and
// moving the mouse with the button held drags the note, as drag_note_to
// describes, until the button is let go: by its right edge to stretch it,
// by the rest of it to move it. Pressing the right button on a note deletes
// it, unless a note is being dragged.
//
// The window is redrawn once for all the clicks and movements that are
// waiting when it comes to look, not once for each, so that a note being
// dragged keeps up with the pointer however fast the mouse reports.
//
// The window works on a copy of the tune. Pressing S with Ctrl held hands
// that copy to `save_asked`: the tune it was given with the notes of the
// first instrument as they are in the window now, one that is being dragged
// where it is, and everything else as it was. What is added, moved,
// stretched and deleted after the last time that was done is lost when the
// window closes, which it does without asking.
//
// While the notes in the window are not the ones that were last saved, or
// that it was opened with if none have been, the title ends in kUnsavedMark:
// from the first change, also in the middle of a drag, until `save_asked`
// returns true or the notes are put back as they were. With nobody to save
// the tune, or after a save that failed, the mark stays.
//
// This is the only part of the program that uses SDL.
bool show_tune(const Tune& tune, const std::string& title, const WindowEvents& events, std::string& error);
