#include "check.h"
#include "tune.h"
#include "window.h"

#include <SDL.h>

#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace {

Tune two_notes() {
    Tune tune;
    tune.bars = 1;
    tune.instruments.resize(1);
    tune.instruments[0].notes = {{0, 96, 60, 0.5, 0}, {96, 96, 64, 0.5, 0}};
    return tune;
}

// How many times a window has said it is open, the notes it has said were
// added, the notes it has said were moved and were stretched, as they were
// and as they are, and the notes it has said were deleted.
int opened = 0;
std::vector<TuneNote> added;
std::vector<std::pair<TuneNote, TuneNote>> moved;
std::vector<std::pair<TuneNote, TuneNote>> stretched;
std::vector<std::pair<TuneNote, std::size_t>> deleted;  // with the number of notes then left
WindowEvents listener() {
    WindowEvents events;
    events.opened = [] { ++opened; };
    events.note_added = [](const TuneNote& note) { added.push_back(note); };
    events.note_moved = [](const TuneNote& from, const TuneNote& to) { moved.push_back({from, to}); };
    events.note_stretched = [](const TuneNote& from, const TuneNote& to) { stretched.push_back({from, to}); };
    events.note_deleted = [](const TuneNote& note, std::size_t left) { deleted.push_back({note, left}); };
    return events;
}

void push_button(Uint32 type, int x, int y, Uint8 button) {
    SDL_Event event{};
    event.type = type;
    event.button.button = button;
    event.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
    event.button.clicks = 1;
    event.button.x = x;
    event.button.y = y;
    CHECK(SDL_PushEvent(&event) == 1);
}

void push_press(int x, int y, Uint8 button = SDL_BUTTON_LEFT) {
    push_button(SDL_MOUSEBUTTONDOWN, x, y, button);
}

void push_release(int x, int y, Uint8 button = SDL_BUTTON_LEFT) {
    push_button(SDL_MOUSEBUTTONUP, x, y, button);
}

void push_click(int x, int y, Uint8 button = SDL_BUTTON_LEFT) {
    push_press(x, y, button);
    push_release(x, y, button);
}

// The mouse moved to a pixel, with the given buttons held.
void push_motion(int x, int y, Uint32 held = SDL_BUTTON_LMASK) {
    SDL_Event event{};
    event.type = SDL_MOUSEMOTION;
    event.motion.state = held;
    event.motion.x = x;
    event.motion.y = y;
    CHECK(SDL_PushEvent(&event) == 1);
}

bool is_note(const TuneNote& note, int start, int length, int pitch) {
    return note.start == start && note.length == length && note.pitch == pitch;
}

void push(SDL_Event event) {
    CHECK(SDL_PushEvent(&event) == 1);
}

// The window stays open until it is told to close, so each test leaves the
// event that closes it waiting before the window is opened.
void test_closes_on_its_close_button() {
    SDL_Event quit{};
    quit.type = SDL_QUIT;
    push(quit);
    std::string error;
    opened = 0;
    CHECK(show_tune(two_notes(), "test", listener(), error));
    CHECK(error.empty());
    CHECK(opened == 1);
}

void test_closes_on_escape_and_on_no_other_key() {
    // A key that is not Escape, a redraw, then Escape. Were the first key to
    // close the window, Escape would be left waiting.
    SDL_Event key{};
    key.type = SDL_KEYDOWN;
    key.key.keysym.sym = SDLK_a;
    push(key);
    SDL_Event exposed{};
    exposed.type = SDL_WINDOWEVENT;
    exposed.window.event = SDL_WINDOWEVENT_EXPOSED;
    push(exposed);
    key.key.keysym.sym = SDLK_ESCAPE;
    push(key);

    std::string error;
    CHECK(show_tune(two_notes(), "test", listener(), error));
    CHECK(error.empty());
    CHECK(SDL_HasEvent(SDL_KEYDOWN) == SDL_FALSE);

    // A tune with no notes opens too.
    push(key);
    CHECK(show_tune(Tune{}, "test", WindowEvents{}, error));
}

void test_a_click_on_the_grid_adds_a_note() {
    // two_notes() is C4 and E4 in one bar: rows of 20 pixels with F5 at the
    // top, and 242 pixels to a beat after a keyboard of 56.
    added.clear();
    push_click(56 + 242 * 2 + 70, 205);                // third beat, second sixteenth, G4
    push_click(56 + 242 * 2 + 70, 205);                // on the note that is now there
    push_click(60, 10, SDL_BUTTON_RIGHT);              // not the left button
    push_click(60, 10, SDL_BUTTON_MIDDLE);
    push_click(30, 300);                               // on the keyboard
    push_click(60, 345);                               // on the C4 of the tune
    push_click(1023, 639);                             // the last sixteenth, bottom row
    SDL_Event quit{};
    quit.type = SDL_QUIT;
    push(quit);

    std::string error;
    CHECK(show_tune(two_notes(), "test", listener(), error));
    CHECK(added.size() == 2);
    if (added.size() == 2) {
        CHECK(added[0].start == 216 && added[0].length == 24 && added[0].pitch == 67);
        CHECK(added[0].velocity == 0.8);
        CHECK(added[1].start == 360 && added[1].length == 24 && added[1].pitch == 46);
    }

    // The notes are added to the window's own tune: the next window on the
    // same tune starts without them.
    added.clear();
    push_click(56 + 242 * 2 + 70, 205);
    push(quit);
    CHECK(show_tune(two_notes(), "test", listener(), error));
    CHECK(added.size() == 1);
}

void test_dragging_a_note_moves_it() {
    // two_notes() is C4 on tick 0 and E4 on tick 96, a beat long each, in
    // one bar: rows of 20 pixels with F5 at the top, so C4 is on lines 340
    // to 359 and E4 on 260 to 279, and 60.5 pixels to a sixteenth after a
    // keyboard of 56.
    added.clear();
    moved.clear();
    // The C4 picked up in its first sixteenth and taken, by way of C#4,
    // five sixteenths to the right and five rows up.
    push_press(100, 350);
    push_motion(130, 330);
    push_motion(400, 250);
    push_release(400, 250);
    // Pressed and let go in one place, it stays.
    push_click(410, 250);
    // Let go somewhere else with no movement reported on the way, it is put
    // down where the button was let go.
    push_press(410, 250);
    push_release(60, 250);
    // The mouse moving with no button held, or with the middle button
    // pressed on a note, drags nothing.
    push_motion(500, 100, 0);
    push_press(60, 250, SDL_BUTTON_MIDDLE);
    push_motion(500, 100, SDL_BUTTON_MMASK);
    push_release(500, 100, SDL_BUTTON_MIDDLE);
    // The E4 taken out of the window past its bottom left corner stops in
    // the corner of the grid.
    push_press(300, 270);
    push_motion(-50, 2000);
    push_release(-50, 2000);
    // Another button pressed and let go on the way does not put the note
    // down: the note that is now on F4 goes on to the first row.
    push_press(100, 250);
    push_motion(100, 150);
    push_click(100, 150, SDL_BUTTON_RIGHT);
    push_motion(100, 5);
    push_release(100, 5);
    // A press on an empty place adds a note there, and that note is not
    // dragged by the same press.
    push_press(700, 500);
    push_motion(300, 300);
    push_release(300, 300);
    SDL_Event quit{};
    quit.type = SDL_QUIT;
    push(quit);

    std::string error;
    stretched.clear();
    deleted.clear();
    CHECK(show_tune(two_notes(), "test", listener(), error));
    CHECK(stretched.empty());
    // The right click on the note that was being dragged deleted nothing.
    CHECK(deleted.empty());
    CHECK(moved.size() == 4);
    if (moved.size() == 4) {
        CHECK(is_note(moved[0].first, 0, 96, 60) && is_note(moved[0].second, 120, 96, 65));
        CHECK(is_note(moved[1].first, 120, 96, 65) && is_note(moved[1].second, 0, 96, 65));
        CHECK(is_note(moved[2].first, 96, 96, 64) && is_note(moved[2].second, 0, 96, 46));
        CHECK(is_note(moved[3].first, 0, 96, 65) && is_note(moved[3].second, 0, 96, 77));
        CHECK(moved[0].second.velocity == 0.5);
    }
    CHECK(added.size() == 1);
    if (added.size() == 1) CHECK(is_note(added[0], 240, 24, 52));

    // A press that starts a drag whose end the window was never told of is
    // followed by another: the first note is put down where it had got to.
    moved.clear();
    push_press(100, 350);
    push_motion(400, 250);
    push_press(300, 270);
    push_release(300, 270);
    push(quit);
    CHECK(show_tune(two_notes(), "test", listener(), error));
    CHECK(moved.size() == 1);
    if (moved.size() == 1) CHECK(is_note(moved[0].second, 120, 96, 65));
}

void test_dragging_the_right_edge_of_a_note_stretches_it() {
    // In two_notes() the C4 on lines 340 to 359 covers columns 56 to 297 and
    // the E4 on lines 260 to 279 columns 298 to 539, with 60.5 pixels to a
    // sixteenth.
    added.clear();
    moved.clear();
    stretched.clear();
    // The C4 by its last column, pulled five sixteenths to the right by way
    // of another row, which does not count. It then ends on column 600.
    push_press(297, 350);
    push_motion(330, 100);
    push_motion(600, 500);
    push_release(600, 500);
    // By the column before its last six it is moved, one sixteenth here.
    push_press(594, 350);
    push_motion(655, 350);
    push_release(655, 350);
    // The E4 by its edge, let go three sixteenths to the left with no
    // movement reported on the way. It then ends on column 358.
    push_press(535, 270);
    push_release(355, 270);
    // Pressed on its edge and let go there, it is as it was.
    push_click(355, 270);
    // Pulled out of the window to the left it keeps its one sixteenth, and
    // to the right it ends with the loop.
    push_press(355, 270);
    push_motion(-500, 270);
    push_release(-500, 270);
    push_press(353, 270);
    push_motion(3000, 270);
    push_release(3000, 270);
    // The edge moved with the middle button, or with none, changes nothing.
    push_press(1020, 270, SDL_BUTTON_MIDDLE);
    push_motion(600, 270, SDL_BUTTON_MMASK);
    push_release(600, 270, SDL_BUTTON_MIDDLE);
    push_motion(400, 270, 0);
    SDL_Event quit{};
    quit.type = SDL_QUIT;
    push(quit);

    std::string error;
    CHECK(show_tune(two_notes(), "test", listener(), error));
    CHECK(added.empty());
    CHECK(stretched.size() == 3);
    if (stretched.size() == 3) {
        CHECK(is_note(stretched[0].first, 0, 96, 60) && is_note(stretched[0].second, 0, 216, 60));
        CHECK(is_note(stretched[1].first, 96, 96, 64) && is_note(stretched[1].second, 96, 24, 64));
        CHECK(is_note(stretched[2].first, 96, 24, 64) && is_note(stretched[2].second, 96, 288, 64));
        CHECK(stretched[0].second.velocity == 0.5);
    }
    CHECK(moved.size() == 1);
    if (moved.size() == 1) CHECK(is_note(moved[0].first, 0, 216, 60) && is_note(moved[0].second, 24, 216, 60));
}

void test_a_right_click_on_a_note_deletes_it() {
    // In two_notes() the C4 on lines 340 to 359 covers columns 56 to 297 and
    // the E4 on lines 260 to 279 columns 298 to 539.
    added.clear();
    moved.clear();
    stretched.clear();
    deleted.clear();
    // Right clicks beside the notes, on the keyboard and outside the window
    // delete nothing, and add nothing either.
    push_click(600, 270, SDL_BUTTON_RIGHT);
    push_click(200, 300, SDL_BUTTON_RIGHT);
    push_click(30, 350, SDL_BUTTON_RIGHT);
    push_click(-20, 350, SDL_BUTTON_RIGHT);
    // Nor does the middle button on a note.
    push_click(200, 350, SDL_BUTTON_MIDDLE);
    // A right click on the E4, by its edge, deletes it.
    push_click(537, 270, SDL_BUTTON_RIGHT);
    // Where it was is then empty: another right click does nothing, and a
    // left click adds a note there.
    push_click(537, 270, SDL_BUTTON_RIGHT);
    push_click(400, 270);
    // That note and the C4 deleted too, by their first and last columns.
    push_click(359, 260, SDL_BUTTON_RIGHT);
    push_click(297, 359, SDL_BUTTON_RIGHT);
    // With no notes left there is nothing to delete, and notes can still be
    // added.
    push_click(200, 350, SDL_BUTTON_RIGHT);
    push_click(200, 350);
    SDL_Event quit{};
    quit.type = SDL_QUIT;
    push(quit);

    std::string error;
    CHECK(show_tune(two_notes(), "test", listener(), error));
    CHECK(moved.empty() && stretched.empty());
    CHECK(deleted.size() == 3);
    if (deleted.size() == 3) {
        CHECK(is_note(deleted[0].first, 96, 96, 64) && deleted[0].second == 1);
        CHECK(deleted[0].first.velocity == 0.5);
        CHECK(is_note(deleted[1].first, 120, 24, 64) && deleted[1].second == 1);
        CHECK(is_note(deleted[2].first, 0, 96, 60) && deleted[2].second == 0);
    }
    CHECK(added.size() == 2);
    if (added.size() == 2) {
        CHECK(is_note(added[0], 120, 24, 64));
        CHECK(is_note(added[1], 48, 24, 60));
    }

    // The notes are deleted from the window's own tune: the next window on
    // the same tune has them again.
    deleted.clear();
    push_click(537, 270, SDL_BUTTON_RIGHT);
    push(quit);
    CHECK(show_tune(two_notes(), "test", listener(), error));
    CHECK(deleted.size() == 1);
    if (deleted.size() == 1) CHECK(is_note(deleted[0].first, 96, 96, 64) && deleted[0].second == 1);
}

// What the window is told to do each time it says it has been redrawn.
int redrawn = 0;
std::vector<SDL_Event> after_redraw;  // pushed after that many redraws, one each

WindowEvents redraw_listener() {
    WindowEvents events = listener();
    events.redrawn = [] {
        if (static_cast<std::size_t>(redrawn) < after_redraw.size()) push(after_redraw[redrawn]);
        ++redrawn;
    };
    return events;
}

void test_movements_that_are_waiting_are_redrawn_once() {
    SDL_Event quit{};
    quit.type = SDL_QUIT;

    // The C4 of two_notes() dragged up a row at a time, 12 rows and back
    // down, over and over: 480 movements that each change the note, all
    // waiting when the window opens. They are one redraw, after which the
    // window is closed.
    moved.clear();
    redrawn = 0;
    after_redraw = {quit};
    push_press(100, 350);
    for (int k = 1; k <= 480; ++k) {
        const int rows_up = k % 24 < 12 ? k % 24 : 24 - k % 24;
        push_motion(100, 350 - 20 * rows_up);
    }
    push_motion(100, 310);
    push_release(100, 310);
    std::string error;
    CHECK(show_tune(two_notes(), "test", redraw_listener(), error));
    CHECK(redrawn == 1);
    // The note is where the last movement left it.
    CHECK(moved.size() == 1);
    if (moved.size() == 1) CHECK(is_note(moved[0].first, 0, 96, 60) && is_note(moved[0].second, 0, 96, 62));
    SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);

    // What comes after a redraw is redrawn in its turn: a click that adds
    // a note once the first click has been drawn, and then the close.
    added.clear();
    redrawn = 0;
    SDL_Event press{};
    press.type = SDL_MOUSEBUTTONDOWN;
    press.button.button = SDL_BUTTON_LEFT;
    press.button.state = SDL_PRESSED;
    press.button.x = 700;
    press.button.y = 500;
    after_redraw = {press, quit};
    push_click(300, 100);
    CHECK(show_tune(two_notes(), "test", redraw_listener(), error));
    CHECK(redrawn == 2);
    CHECK(added.size() == 2);
    SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);

    // Movements that change nothing are not redrawn: the mouse moving with
    // no button held, and a note dragged about inside its own sixteenth
    // and row.
    redrawn = 0;
    after_redraw = {};
    push_motion(500, 100, 0);
    push_press(100, 350);
    push_motion(105, 345);
    push_motion(100, 355);
    push_release(100, 350);
    push(quit);
    CHECK(show_tune(two_notes(), "test", redraw_listener(), error));
    CHECK(redrawn == 0);
}

void test_says_why_when_no_window_can_be_opened() {
    CHECK(setenv("SDL_VIDEODRIVER", "no-such-driver", 1) == 0);
    std::string error;
    opened = 0;
    CHECK(!show_tune(two_notes(), "test", listener(), error));
    CHECK(!error.empty());
    CHECK(opened == 0);
}

// With no screen SDL falls back to a driver whose windows are shown nowhere.
// That is refused, where it would otherwise wait for ever.
void test_refuses_a_window_nobody_can_see() {
    CHECK(unsetenv("SDL_VIDEODRIVER") == 0);
    CHECK(unsetenv("DISPLAY") == 0);
    CHECK(unsetenv("WAYLAND_DISPLAY") == 0);

    // Only where that is what SDL does: started from a text console it may
    // find the screen itself.
    const bool has_video = SDL_InitSubSystem(SDL_INIT_VIDEO) == 0;
    const std::string driver = has_video ? SDL_GetCurrentVideoDriver() : "";
    if (has_video) SDL_QuitSubSystem(SDL_INIT_VIDEO);
    if (driver != "offscreen") return;

    SDL_Event quit{};
    quit.type = SDL_QUIT;
    push(quit);
    std::string error;
    opened = 0;
    CHECK(!show_tune(two_notes(), "test", listener(), error));
    CHECK(error.find("there is no screen") != std::string::npos);
    CHECK(opened == 0);
    SDL_FlushEvent(SDL_QUIT);

    // Asked for by name, it is a window like any other.
    CHECK(setenv("SDL_VIDEODRIVER", "offscreen", 1) == 0);
    push(quit);
    CHECK(show_tune(two_notes(), "test", listener(), error));
}

}  // namespace

int main() {
    // SDL's dummy video driver opens windows that are shown nowhere, so this
    // runs without a screen.
    CHECK(setenv("SDL_VIDEODRIVER", "dummy", 1) == 0);
    CHECK(SDL_Init(SDL_INIT_EVENTS) == 0);

    test_closes_on_its_close_button();
    test_closes_on_escape_and_on_no_other_key();
    test_a_click_on_the_grid_adds_a_note();
    test_dragging_a_note_moves_it();
    test_dragging_the_right_edge_of_a_note_stretches_it();
    test_a_right_click_on_a_note_deletes_it();
    test_movements_that_are_waiting_are_redrawn_once();
    test_says_why_when_no_window_can_be_opened();
    test_refuses_a_window_nobody_can_see();

    SDL_Quit();
    return check_result();
}
