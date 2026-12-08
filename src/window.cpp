#include "window.h"

#include "roll.h"

#include <SDL.h>

#include <cstring>

namespace {

// Where SDL finds no screen it falls back to its "offscreen" driver, whose
// windows are shown nowhere, and the program would wait for ever on a window
// nobody can see or close. That driver counts as a window only when it was
// asked for by name.
bool has_no_screen() {
    const char* asked = SDL_GetHint(SDL_HINT_VIDEODRIVER);
    const char* driver = SDL_GetCurrentVideoDriver();
    const bool chosen_by_sdl = asked == nullptr || asked[0] == '\0';
    return chosen_by_sdl && driver != nullptr && std::strcmp(driver, "offscreen") == 0;
}

// The piano roll of a tune in an open window.
class RollWindow {
public:
    RollWindow(SDL_Window* window, const Tune& tune)
        : window_(window),
          // Of the first instrument only: the window has no way to show
          // or choose another yet.
          notes_(tune.instruments.empty() ? std::vector<TuneNote>{} : tune.instruments.front().notes),
          // Fitted once, so that the rows stay where they are as notes are added.
          layout_(fit_roll(notes_, loop_ticks(tune), kWindowWidth, kWindowHeight)),
          image_(draw_roll(notes_, layout_)) {}

    // Brings the picture up to date with the notes, if they have changed
    // since it was drawn, and copies it into the window. The window's own
    // pixels are lost whenever something covers it, so this is done again
    // each time it is uncovered.
    bool present() {
        if (stale_) {
            image_ = draw_roll(notes_, layout_);
            stale_ = false;
        }
        SDL_Surface* picture = SDL_CreateRGBSurfaceWithFormatFrom(
            image_.pixels.data(), image_.width, image_.height, 32, image_.width * 4, SDL_PIXELFORMAT_RGB888);
        if (picture == nullptr) return false;
        SDL_Surface* screen = SDL_GetWindowSurface(window_);
        const bool ok = screen != nullptr && SDL_BlitSurface(picture, nullptr, screen, nullptr) == 0 &&
                        SDL_UpdateWindowSurface(window_) == 0;
        SDL_FreeSurface(picture);
        return ok;
    }

    // The left button pressed at a pixel of the window: on a note it picks
    // the note up, elsewhere it may add one. Returns whether it added a note,
    // which is then in `added` and in the picture the next time it is
    // presented.
    bool press(int x, int y, TuneNote& added) {
        dragging_ = pick_up_note(layout_, notes_, x, y, drag_);
        if (dragging_ || !add_note_at(layout_, notes_, x, y, added)) return false;
        stale_ = true;
        return true;
    }

    // The right button pressed at a pixel of the window. Returns whether it
    // deleted a note, which is then in `deleted` and gone from the picture
    // the next time it is presented. While a note is being dragged it
    // deletes nothing.
    bool right_press(int x, int y, TuneNote& deleted) {
        if (dragging_ || !delete_note_at(layout_, notes_, x, y, deleted)) return false;
        stale_ = true;
        return true;
    }

    std::size_t note_count() const { return notes_.size(); }

    // The mouse moved to a pixel, which may be outside the window. Returns
    // whether that changed a note that is being dragged; the picture shows
    // it the next time it is presented.
    bool move(int x, int y) {
        if (!dragging_ || !drag_note_to(layout_, notes_, drag_, x, y)) return false;
        stale_ = true;
        return true;
    }

    // The left button let go, which puts down a note that is being dragged.
    // Returns whether one was put down other than it was picked up, with the
    // note as it was and as it is, and whether it was stretched or moved.
    bool release(TuneNote& from, TuneNote& to, bool& stretched) {
        if (!dragging_) return false;
        dragging_ = false;
        from = drag_.from;
        to = notes_[drag_.index];
        stretched = drag_.stretching;
        return to.start != from.start || to.pitch != from.pitch || to.length != from.length;
    }

private:
    SDL_Window* window_;
    std::vector<TuneNote> notes_;  // the window's own, edited freely
    RollLayout layout_;
    Image image_;
    bool stale_ = false;  // the notes have changed since the picture was drawn
    bool dragging_ = false;
    RollDrag drag_;
};

// Runs the window until it is closed. Returns false if SDL failed.
bool run(RollWindow& roll, const WindowEvents& events) {
    if (!roll.present()) return false;
    if (events.opened) events.opened();
    const auto put_down = [&] {
        TuneNote from;
        TuneNote to;
        bool stretched = false;
        if (!roll.release(from, to, stretched)) return;
        const auto& tell = stretched ? events.note_stretched : events.note_moved;
        if (tell) tell(from, to);
    };
    SDL_Event event;
    for (;;) {
        if (SDL_WaitEvent(&event) == 0) return false;
        // Everything that is waiting is worked through before the window is
        // redrawn, once. A redraw takes longer than a mouse takes to report
        // its next movement, so with one for each a dragged note would fall
        // behind the pointer.
        bool redraw = false;
        do {
            if (event.type == SDL_QUIT) return true;
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) return true;
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_EXPOSED) {
                redraw = true;
            } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
                // In case the last drag ended where the window was not told.
                put_down();
                TuneNote added;
                if (roll.press(event.button.x, event.button.y, added)) {
                    redraw = true;
                    if (events.note_added) events.note_added(added);
                }
            } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_RIGHT) {
                TuneNote deleted;
                if (roll.right_press(event.button.x, event.button.y, deleted)) {
                    redraw = true;
                    if (events.note_deleted) events.note_deleted(deleted, roll.note_count());
                }
            } else if (event.type == SDL_MOUSEMOTION) {
                if (roll.move(event.motion.x, event.motion.y)) redraw = true;
            } else if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT) {
                // The note is put down where the button was let go, even if
                // no movement was reported on the way there.
                if (roll.move(event.button.x, event.button.y)) redraw = true;
                put_down();
            }
        } while (SDL_PollEvent(&event) == 1);
        if (redraw) {
            if (!roll.present()) return false;
            if (events.redrawn) events.redrawn();
        }
    }
}

}  // namespace

bool show_tune(const Tune& tune, const std::string& title, const WindowEvents& events, std::string& error) {
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        error = SDL_GetError();
        return false;
    }
    if (has_no_screen()) {
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        error = "there is no screen; to run without one, start it under xvfb-run -a";
        return false;
    }
    bool ok = false;
    SDL_Window* window = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          kWindowWidth, kWindowHeight, 0);
    if (window != nullptr) {
        RollWindow roll(window, tune);
        ok = run(roll, events);
    }
    if (!ok) error = SDL_GetError();
    if (window != nullptr) SDL_DestroyWindow(window);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    return ok;
}
