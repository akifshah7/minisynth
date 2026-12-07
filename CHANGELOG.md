# Changelog

## 2026-12-07

### End of the day: the window

Where things stand after the window work, which came after the end-of-day summary for tune files further down. The five entries below this one, newest first, have the detail.

- Built: the piano roll window, `minisynth open <tune.txt>`, and four edits in it with the mouse: a click on the grid adds a note, dragging a note moves it, dragging its right edge stretches it, and a right click deletes it.
- Nothing is saved. The window works on its own copy of the notes, so every change is gone when it closes and the tune file is never written. `open` prints each change as it is made, as lines of a tune file, and that is all that is kept.
- The window makes no sound. Live playback is not built.
- A rebuild from nothing gives no compiler warnings and all nine CTest programs pass: `wav`, `measure`, `envelope`, `note`, `oscillator`, `tune`, `roll`, `window` and `cli`. Nothing was failing. The commands in `README.md` all run, the one that clicks and drags under `xvfb-run` included.
- The wave commands and `render` write the same bytes as at the last commit: 22 files compared, five of each wave and the two tunes.
- `FEATURES.md` is brought up to date. The window lines that are built were ticked as they were built, with their checks; what follows is new today.

Tried in the window of `tunes/scale.txt` under `xvfb-run`, with `xdotool` as the mouse, one after another:

| What | Where, in pixels | What `open` printed |
|---|---|---|
| Click | 700, 150 | `added note 504 24 D5 0.8` |
| Drag | 705, 150 to 770, 230 | `moved note 504 24 D5 0.8 to note 552 24 A#4 0.8` |
| Drag of the right edge | 779, 230 to 870, 232 | `stretched note 552 24 A#4 0.8 to note 552 96 A#4 0.8` |
| Right click | 800, 230 | `deleted note 552 96 A#4 0.8, 8 notes left` |

After each one a screenshot of the window matched the picture drawn in memory from the same notes, pixel for pixel. After the last it was the picture of the file again, the eight notes of the scale.

Settled:

- A right click is what deletes a note.
- The roll is drawn into a picture in memory and the window only shows it, so the drawing and all four edits are tested without a window. `DESIGN.md` says so.

Still "for now", and listed in `FEATURES.md` under "To decide":

- The window: 1024 by 640, not resizable, all piano roll, with the rows fitted to the notes of the tune and the whole loop across the width.
- A new note is a sixteenth long at velocity 0.8, and the grid is always sixteenths.
- Moving and stretching go by whole sixteenths and do not snap to the grid. A note stops at the ends of the loop and at the top and bottom rows.
- The edge of a note is its last 6 pixels, and only the right edge can be dragged.
- Notes of the same pitch may lie over each other.

Not built, and now listed in `FEATURES.md` under "Window":

- Saving from the window, which waits for the tune file writer, and loading another tune from it.
- Undo. A deleted, moved or stretched note cannot be had back.
- Scrolling. Only the rows the window opened with can be seen or reached.
- Sound from the window.

Questions that came up and are now listed under "To decide":

- Whether the roll shows velocity and lets it be changed.
- Whether the window shows which note is picked up, and where the edge of a note is.
- Whether a note can be deleted from the keyboard as well.
- What the window does when an edit makes a 17th note sound at once.
- Whether closing the window asks first when there are changes that are not saved.
- Whether `open` goes on printing each change once the window can save.

Added to "Later": a window that can be resized, and zooming in on a long loop.

Known limits:

- That the window shows the picture is checked by hand, with a screenshot under `xvfb-run`. CTest opens the window only with SDL's dummy video driver, which shows nothing.
- Nobody has used the window with a real mouse. Every click and drag today was made by `xdotool`.

### Deleting a note with a right click

A right click on a note in the piano roll deletes it. With this the roll can add, move, stretch and delete notes; nothing is saved yet.

Added:

- Pressing the right mouse button on a note deletes it, from any pixel of the note, its edge included. The note is gone from the picture at once.
- `open` prints the note that went and how many are left: `deleted note 552 96 A#4 0.8, 8 notes left`.
- A right click beside a note, on the keyboard or outside the rows does nothing, and adds nothing.
- Where notes lie over each other the right click deletes the one drawn on top, the one a left press would pick up, and the note under it stays.
- `delete_note_at` in `src/roll.cpp` does the work on the list of notes it is given, with no window.
- Delete checks in `test_roll` and `test_window`, and the printed line in `test_cli`.

Measured, with `xdotool` in the window of `tunes/scale.txt` under `xvfb-run`:

- The click, the drag and the pull of the last three entries were repeated, which leaves an `A#4` a beat long on tick 552, over columns 752 to 872 of lines 221 to 239. A right click on the pixel 800 across and 230 down then printed `deleted note 552 96 A#4 0.8, 8 notes left`.
- The notes left are the eight of the scale as they are in the file, each a beat long at velocity 0.5: `C4` on tick 0, `D4` on 96, `E4` on 192, `F4` on 288, `G4` on 384, `A4` on 480, `B4` on 576 and `C5` on 672.
- The screenshot after the right click is the picture of `tunes/scale.txt` drawn in memory from the file: 0 of 655360 pixels differ. It differs from the screenshot before the right click in 2299 pixels, the 121 by 19 of the note.
- Right clicks on an empty place, on the keyboard and one line above the `C4`, and a middle click on the `C4`, printed nothing and changed nothing.
- A right click on the `E4` while it was being dragged with the left button did nothing, and the drag went on: `moved note 192 96 E4 0.5 to note 192 96 G5 0.5`.
- A right click on the line along the top of the `C4`'s row deleted the `C4`, and one on the last column of the `C5` deleted the `C5`. A left click where the `C4` had been then added a note there, and a right click deleted that one: `6 notes left`.

Changed:

- A right click used to do nothing anywhere. On a note it now deletes it.
- The line `open` prints when the window is up mentions the right click.
- The window tells `open` of a deletion through `note_deleted` in `WindowEvents`, with the number of notes in its own list.

Decided for now:

- The note goes when the button is pressed, without being asked about.
- A right click while a note is being dragged does nothing.
- Only the right button deletes. There is no key for it.

Known limits:

- A deleted note cannot be had back: there is no undo yet. It is in the tune file still, since nothing is saved, and back the next time the tune is opened.
- `open` prints each change as it happens and the number of notes left after a deletion, but has no way to list the notes that are in the window.

### Stretching a note by its right edge

A note in the piano roll can be made longer or shorter by dragging its right edge. Notes still cannot be deleted, and nothing is saved.

Added:

- Pressing the left button on the last 6 pixels of a note picks it up by its end. Moving the mouse with the button held then changes its length, and letting go leaves it so. Pressing anywhere else on the note moves it, as before.
- The length changes by one sixteenth for each grid line the pointer crosses, so the end of the note stays just right of the pointer. The start and the row do not change, whatever row the pointer wanders into.
- A note gets no shorter than a sixteenth, and its end goes no further than the end of the loop. The pointer may go on, also out of the window.
- When the button is let go `open` prints the note as it was and as it is: `stretched note 552 24 A#4 0.8 to note 552 96 A#4 0.8`. A note let go at the length it had prints nothing.
- Of a note under 12 pixels wide the right half is its edge, so there is always a part to move it by.
- `drag_note_to` in `src/roll.cpp` does both kinds of drag. `pick_up_note` says which it is, in `RollDrag::stretching`.
- Stretch checks in `test_roll` and `test_window`, and the printed line in `test_cli`.

Measured, with `xdotool` in the window of `tunes/scale.txt` under `xvfb-run`:

- The click and the drag of the last two entries were repeated, which leaves an `A#4` a sixteenth long on tick 552, over columns 752 to 781. The button was then pressed on 779, 230, moved to 870, 232 in four steps and let go. That printed `stretched note 552 24 A#4 0.8 to note 552 96 A#4 0.8`. Worked out by hand: a sixteenth is 30.25 pixels, so 779 is in the 24th sixteenth and 870 in the 27th, three further on, and 24 ticks and three more sixteenths are 96, a beat. The note now runs from tick 552 to tick 648.
- The screenshot after the pull has the note over columns 752 to 872. Against the picture drawn in memory from the same notes, 0 of 655360 pixels differ, and it differs from the screenshot before the pull in 1746 pixels, all at the end of the note.
- The `A4` of the scale, a beat long, pulled two sixteenths to the left printed `stretched note 480 96 A4 0.5 to note 480 48 A4 0.5`. A screenshot on the way, with the button still held one sixteenth in, has it 72 ticks long.
- The `G4` pulled out of the window to the right printed `stretched note 384 96 G4 0.5 to note 384 384 G4 0.5`, to the end of the loop. The `F4` pulled far to the left printed `stretched note 288 96 F4 0.5 to note 288 24 F4 0.5`.
- A click on an edge with no movement and a pull with the right button printed nothing. The `D4` pressed one column left of its last six was moved, not stretched.

Changed:

- The last 6 pixels of a note used to move it like the rest. They now stretch it.
- The line `open` prints when the window is up mentions the right edge.
- The window tells `open` of a stretch through `note_stretched` in `WindowEvents`.

Decided for now:

- Only the right edge can be dragged. The start of a note changes by moving it.
- A stretch changes the length by whole sixteenths and does not snap the end to the grid: a triplet of 32 ticks can be 8, 32, 56 and so on.
- A note written to last beyond the end of the loop is stretched from the length it has in the loop. So once it is stretched it has lost what was written past the end; let go where it was picked up, it keeps it.
- A note stretched over a later note of the same pitch leaves that note there, under it.

Known limits:

- Nothing shows where the edge is: the pointer does not change over it, and the note is drawn the same all along.
- In a loop of 6 bars or more a sixteenth note is under 12 pixels wide, so half of it is its edge. In the longest loops it is 2 pixels wide, one to move it by and one to stretch it by.
- What is stretched is gone when the window closes, like what is added and moved.

### Moving a note by dragging it

A note in the piano roll can be picked up with the left mouse button and dragged somewhere else. Notes still cannot be resized or deleted, and nothing is saved.

Added:

- Pressing the left button on a note picks it up, and moving the mouse with the button held moves the note. It is drawn in its new place as it goes, and put down where the button is let go.
- The note goes into the row the pointer is in, and moves by as many sixteenths as the pointer has crossed grid lines. So the part of the note that was picked up stays under the pointer, the note keeps its length, and a note that began off the grid stays as far off it.
- The note stops at the top and bottom rows of the window, at the start of the loop, and where its end reaches the end of the loop. The pointer may go on, also out of the window.
- When the button is let go `open` prints the note as it was and as it is: `moved note 504 24 D5 0.8 to note 552 24 A#4 0.8`. A note put down where it was picked up prints nothing.
- `pick_up_note` and `drag_note_to` in `src/roll.cpp` do the work on the list of notes they are given, with no window.
- Drag checks in `test_roll` and `test_window`, and the printed line in `test_cli`.

Measured, with `xdotool` in the window of `tunes/scale.txt` under `xvfb-run`:

- After a click on the pixel 700 across and 150 down had added the `D5` on tick 504, the button was pressed on 705, 150, moved to 770, 230 in five steps and let go. That printed `moved note 504 24 D5 0.8 to note 552 24 A#4 0.8`. Worked out by hand: a sixteenth is 30.25 pixels, so 705 is in the 22nd sixteenth and 770 in the 24th, two further on, which is 48 ticks; and 80 pixels down is four rows of 20, from `D5` to `A#4`. Tick 552 is the last sixteenth of the second beat of bar 2.
- A screenshot with the button still held on 760, 215 has the note on tick 552 as `B4`, and the screenshot after the drag has it as `A#4` over columns 752 to 781 and lines 221 to 239. Each matches the picture drawn in memory from the same notes: 0 of 655360 pixels differ. The picture after the drag differs from the one before it in the old box and the new one, 1159 pixels, and nowhere else.
- The `C4` of the scale dragged out of the window past its bottom left corner and let go there printed `moved note 0 96 C4 0.5 to note 0 96 D3 0.5`: the bottom row, still at the start of the loop.
- The `C5` pressed on, moved in one jump and let go printed `moved note 672 96 C5 0.5 to note 120 96 E5 0.5`.
- A click on a note with no movement, and a drag with the right button, printed nothing and changed nothing.

Changed:

- A press on a note used to do nothing. It now picks the note up.
- The line `open` prints when the window is up mentions dragging.

Decided for now:

- A drag moves a note by whole sixteenths and does not snap its start to the grid.
- A note cannot be dragged to hang over the end of the loop. One that already runs past the end, as a tune file may have it, moves up, down and left with the length it was written with, and not right.
- A note put down on another note of the same pitch leaves both there, one drawn over the other. Where notes lie over each other a press picks up the one drawn on top.
- The press that adds a note does not go on to drag it. It takes a second press.
- Escape during a drag closes the window like at any other time.

Known limits:

- What is moved is gone when the window closes, like what is added.
- A note can only be dragged to rows the window shows, and it does not scroll.
- Nothing shows which note is picked up, other than that it moves.
- A drag cannot be undone or abandoned halfway: there is no undo yet.

### Adding a note with a click

The first editing. A click on the grid of the piano roll adds a note. Nothing else can be edited, and the note is not saved.

Added:

- A click of the left mouse button on an empty place of the grid adds a note there and draws it. The note is in the row that was clicked, begins on the sixteenth the click fell in and is a sixteenth long, 24 ticks, at velocity 0.8.
- `open` prints each note as the line of a tune file it would be: `added note 504 24 D5 0.8`.
- A click on a note that is already there adds nothing. Nor does a click on the keyboard, under the lowest row, or of another mouse button.
- `add_note_at` in `src/roll.cpp` does the work on the list of notes it is given, with no window. `tick_at` and `note_at` turn a pixel back into a tick and a note.
- `note_name` in `src/note.cpp`, the reverse of `parse_note`: 69 is `A4`.
- Click checks in `test_roll` and `test_window`, `note_name` checks in `test_note`, and the printed line in `test_cli`.

Measured, with `xdotool` clicking in the window of `tunes/scale.txt` under `xvfb-run`:

- A click on the pixel 700 across and 150 down printed `added note 504 24 D5 0.8`. Worked out by hand: the roll begins 56 pixels in and a sixteenth is 30.25 pixels, so 644 pixels in is the 22nd sixteenth, which begins at tick 504, the second sixteenth of the second beat of bar 2. Rows are 20 pixels from `A5` at the top, so 150 down is the 8th row, `D5`.
- The screenshot after the click has a note over columns 691 to 721 and lines 141 to 159, 589 pixels, and differs from the picture before the click in those pixels only. Against the picture drawn in memory from the nine notes, 0 of 655360 pixels differ.
- Seven clicks one after another, on an empty place, the same place again, the `C4` of the scale, the keyboard, two corners of the grid and one more empty place, printed four notes: `504 24 D5`, `744 24 D3`, `0 24 A5` and `192 24 F#4`. The screenshot again matched the picture in memory.
- Clicks of the right button, the middle button and the wheel left the window as it was.

Changed:

- The rows of the window are fitted to the tune when it opens and stay where they are as notes are added.
- The line `open` prints when the window is up ends `click on the grid to add a note, close the window or press Escape to quit`.
- The window tells `open` what happens through a `WindowEvents` value, which replaces the single function it called once it was up.

Decided for now:

- A new note is a sixteenth long at velocity 0.8, the velocity in the design's example.
- The grid is sixteenths, whatever the length of the loop.
- The note is added when the button goes down.
- A click on a note does nothing. That is left for moving and deleting.

Known limits:

- The notes that are added are gone when the window closes. The window works on its own copy of the tune and there is no tune file writer yet.
- Only rows the window shows can be clicked, and it does not scroll: in `tunes/scale.txt` that is `D3` to `A5`.
- In a loop of 61 bars or more a sixteenth is under a pixel wide, so a click cannot choose between neighbouring sixteenths, and the note is drawn 2 pixels wide.
- A note added in the sixteenth before a note of the same pitch that starts inside that sixteenth overlaps it.
- Nothing is checked against the 16 voices: a 17th note at once can be added.

### Piano roll window

The first window. `minisynth open <tune.txt>` shows the notes of a tune file as a piano roll. Nothing can be edited or played yet.

Added:

- `minisynth open <tune.txt>` reads a tune file and opens a window of 1024 by 640 pixels, titled `minisynth - <tune.txt>`. Its close button or the Escape key closes it. Once the window is up it prints `showing tunes/scale.txt: 8 notes, 2 bars at 120 beats per minute; close the window or press Escape to quit`.
- `src/roll.cpp`: the piano roll, drawn into a picture in memory. It is given a list of notes and a layout and knows nothing about SDL or the tune file.
  - Time runs to the right. The whole loop is spread over the width, so the right edge is the end of the loop.
  - Pitch runs upward, one row to a semitone. The rows of black keys are darker, and a lighter line lies between each B and the C above it.
  - A keyboard down the left side shows which row is which key. There are no letters yet, so a red dot marks middle C, `C4`.
  - Lines mark the bars, the beats and the sixteenths, each fainter than the last. Beats under 4 pixels apart and sixteenths under 8 are left out.
  - A note is an orange box from its start to the end of its length. A note written to last beyond the end of the loop ends at the right edge, as it sounds. A note is at least 2 pixels wide, so a short one in a long loop still shows.
- `src/window.cpp`: the window, which copies the picture to the screen and copies it again whenever the window is uncovered. It is the only file that uses SDL, and is built as a library of its own, so everything else builds and is tested without SDL.
- `test_roll` and `test_window`, an eighth and ninth CTest program, and `open` checks in `test_cli`.
- `README.md` has the command that takes a screenshot of the window under `xvfb-run`.

Measured:

- In the picture of `tunes/scale.txt` a beat is 121 pixels wide and a row 20 tall. The first note, `C4`, covers columns 56 to 176 and lines 421 to 439, and each of the other seven begins in the column the one before ends at, higher up. No pixel outside the eight boxes has a note's colour.
- A screenshot of the window under `xvfb-run` against the picture in memory: 0 of 655360 pixels differ, for `tunes/scale.txt`, for `tunes/chords.txt`, and for a tune of 64 bars with 130 notes from `C0` to `B9`.
- After the window is hidden and shown again the screenshot is the same. With the redraw taken out, all 655360 pixels differ.

Changed:

- `run_command_line` takes the function that shows a window as a fourth value. `src/main.cpp` passes the real one, and `test_cli` one that opens nothing.
- The usage message lists `open`.
- `DESIGN.md` says the roll is drawn into a picture in memory and how the window is tested.

Decided for now:

- The window cannot be resized, and all of it is the piano roll.
- The rows are fitted to the tune: as tall as will show all its notes with two spare rows above and below, up to 20 pixels, with the notes in the middle. `tunes/scale.txt` shows `D3` to `A5`, and a tune with notes from `C0` to `B9` gets rows of 5 pixels. A tune without notes shows the same rows as the scale.
- Every note is the same colour. Velocity is not shown.
- `open` shows a tune that `render` refuses for having 17 notes at once.
- On a machine with no screen `open` fails with `could not open a window: there is no screen; to run without one, start it under xvfb-run -a`. SDL would otherwise open a window that is shown nowhere and wait on it for ever.

Known limits:

- There is no scrolling or zooming. A 64-bar loop has 15 pixels to a bar, and a sixteenth note in it is drawn 2 pixels wide where it should be under 1.
- Two notes of the same pitch that overlap are drawn as one box over the other, and the same note written twice looks like one note.
- Nothing names the octaves but the dot on middle C, and a tune whose rows do not reach middle C has no dot.
- That the window shows the picture is checked by hand with a screenshot, not by CTest. `test_window` only opens and closes a window with SDL's dummy video driver.

### End of the day: tune files

Where things stand after the tune file work, which came after the end-of-day summary further down. The five entries below this one, newest first, have the detail.

- Built: the tune file reader, `minisynth render`, chords and other notes that sound together, notes cut off at the end of the loop, and `amp_release`. Fixed: `info` on a folder.
- A tune file can now hold a tempo, a number of bars, three knobs (`osc1_wave`, `amp_attack`, `amp_release`) and any notes that start inside the loop, up to 16 sounding at once. The other 14 knobs are refused by name.
- A rebuild from nothing gives no compiler warnings and all seven CTest programs pass: `wav`, `measure`, `envelope`, `note`, `oscillator`, `tune` and `cli`. Nothing was failing. The commands in `README.md` all run.
- The wave commands write the same bytes as at the last commit.
- `FEATURES.md` is brought up to date. Newly ticked beyond the tune file lines: velocity scales loudness, the release of the envelope, same tune same samples, and robustness for the knobs that are built.

Settled, and no longer "for now":

- The tune file is the format in `DESIGN.md`.
- A tick goes to its nearest sample.
- A note written past the end of the loop is cut off there. One that starts at or after the end is refused.
- A render lets the last release ring out, so the file can be longer than the loop. `DESIGN.md` now says so and no longer lists it as undecided.

Still "for now", and listed in `FEATURES.md` under "To decide":

- Notes are added up with nothing to turn them down, and `render` warns when the file is clipped. This waits for the master level.
- A 17th note sounding at once is refused. This waits for the rule for which note gives way.
- The defaults `saw`, 0.005 and 0.3 seconds, the range of the tempo and the bars, and the straight line of the release.

Questions that came up and are now listed there too:

- Whether a note released partway up its attack takes the whole release time or keeps the slope.
- Whether the same note written twice is two notes.
- What the reader does with a note length too large to be a number of ticks.
- What becomes of a release that runs past the end of the loop in loop playback.

Added to "Later": `info` naming more than one pitch, and a render that brings the last release round to the start of the loop.

### Release

`amp_release` works in the tune file. A note now holds to the end of its length and then fades out over that many seconds. The fixed 5 ms fade inside the note is gone from tunes.

Added:

- `amp_release <seconds>` in the instrument, from 0.001 to 5 seconds, the range in `DESIGN.md`.
- The release in `src/envelope.cpp`: from `release()` on the level falls in a straight line to 0, which it reaches when the release time is up. It falls from the level the note has reached, so a note released halfway up its attack fades from a half, over the whole release time.
- The wave goes on through the release without a break, so a note is its wave times one envelope: up over `amp_attack`, level to the end of its length, down over `amp_release`.
- `test_envelope` checks the release, `test_tune` every sample of a note against the wave and the two straight lines worked out by hand, and `test_cli` the release in a file.

Changed:

- A note sounds at its full height to the last sample of its length. Before, its last 5 ms were a fade.
- The next note may begin while the one before is still fading out. The two are added up like any notes that sound together, and can clip like them.
- The WAV file is as long as the loop, or longer by as much as the last release runs past the end of it: `2 bars at 120 beats per minute, 4.1 s with 0.1 s of release after the loop, 196800 samples`. When every release is over before the end of the loop the file is the loop, as before.
- A note cut off at the end of the loop is held to the end of the loop and released there, so its release follows the loop.
- A note keeps its voice until its release is over. The 17th note sounding at once is counted that way, and the message says so: `counting those still fading out`. A chord of 16 can be followed by another only once its releases are over.
- That count moved from the reader to `can_play` in `src/render.cpp`, because it now depends on where the samples fall. `render` reports it as `cannot play <file>: line 21: …`. Each note remembers the line it was read from.
- `tunes/scale.txt` has `amp_release 0.1` and velocities of 0.5, and `tunes/chords.txt` has `amp_release 0.3` and velocities that add up to 0.48 a chord. Two notes, or two chords, sound together for a moment, and stay under full scale.
- The render makes its notes from the oscillator and the envelope directly. `src/tone.cpp` is used by the wave commands only.

Unchanged:

- The wave commands, with their 5 ms fades and `--attack`: 36 files compared with the last commit, byte for byte.

Measured, for a square on A4 at velocity 0.5 with `amp_release 0.1`, written as `note 96 96` at 133 beats per minute. Its length ends at sample 43308 and the release is 4800 samples:

- For its whole length the file is the test tone `minisynth square A4 2 0.5 --attack 0.005`: 0 of 21654 samples differ, and the last three before the release are 16384, the full height.
- On the flat parts of the square the release is on the straight line, in sample values against the line: 16377 against 16376.7 after 2 samples, 14745 against 14745.1 after 480, 8185 against 8184.9 after 2402, 1638 against 1638.3 after 4320, 34 against 34.1 after 4790, and 3 against 3.4 at the last. The sample after that is 0, and so is every one to the end of the file.
- Over all 4800 samples the file is within 1 sample value of the test tone turned down along that line.

Decided for now:

- The release always takes the release time, from whatever level it starts at. It does not keep the slope of a release from the top.
- A file without `amp_release` gets 0.3 seconds, the value in the design's example. So a tune with no such line rings on after each note.
- A render lets the last release ring out. `DESIGN.md` leaves this open.
- The test tones keep their fixed fades.

Known limits:

- With no master level, a note that begins under the release of the one before adds to it: two notes at velocity 0.8 one after the other reach 1.59 with `amp_release 0.5`. The clipping warning says so.
- Long releases use up voices. Sixteen notes followed by any note on the tick they end on is a 17th and is refused, whatever the release.
- A release that runs past the end of the loop is written after the loop. It does not come round to the start of the loop, as it would in loop playback.

### `info` on a folder

Fixed:

- `minisynth info` given a folder in place of a WAV file stopped with an uncaught exception. It now prints `could not read <folder>: the file could not be read` and exits with 1, as `render` does for a folder in place of a tune file. The fault was in `read_wav` in `src/wav.cpp`, where a folder opens like a file and fails only when read.
- `test_wav` and `test_cli` check it. Both stopped at the new check before the fix.

Settled:

- A note that starts at or after the end of the loop stays refused.

### Notes that run past the end of the loop

A note written to last beyond the end of the last bar is now cut off there. It was refused before.

Changed:

- Such a note sounds exactly as if it had been written to end with the loop: it stops at the last sample of the loop and its last 5 ms are the fade. The file is still the loop and no longer.
- The reader keeps the length the note was written with. The cut is made when the tune is played.
- The line `render` prints says how many notes were cut: `2 notes, 1 cut off at the end of the loop, 1 bar at 120 beats per minute`.
- A note that starts at or after the end of the loop is still refused, with its line: none of it would sound.
- `DESIGN.md` gives the new rule in place of "a note must end at or before the end of the loop".

Measured, for a square on A4 at velocity 0.5 written as `note 288 400` in one bar at 120 beats per minute, so that it starts at sample 72000 and the loop ends 24000 samples later:

- The file is byte for byte the file of `note 288 96`, and its last 24000 samples are those of `minisynth square A4 0.5 0.5 --attack 0.005`.
- Along the fade the flat parts of the square are on the S-curve, in sample values against the curve: 16384 against 16383.5 with 240 samples to go, 8192 against 8191.7 with 120, 2399 against 2399.3 with 60, 401 against 400.9 with 24, 18 against 17.5 with 5, and 0 at the last sample.

Settled:

- The clipping warning stays as it is for now.

Known limits:

- A cut note gets no release tail. That waits for the release and for the decision on whether a render lets the last tail ring out.

### Chords

Notes in a tune may now sound together. They were refused before.

Added:

- Two or more notes on the same tick play as a chord. A note may also start while others are sounding, or lie inside a longer one. Each note is made as before and they are added up.
- `render` warns when the notes add up past full scale, and still writes the file: `warning: the notes add up to 2.4 of full scale at their loudest, and 23591 samples were clipped; lower the velocities of the notes that sound together`. That is three square waves on A4 at velocity 0.8, half a second long.
- `tunes/chords.txt`: four chords of triangles over a bass line, the last one spread out. Its four notes at a time have velocities that add up to 0.95, and the file peaks at 0.8355 of full scale.
- Chord checks in `test_tune` and `test_cli`.

Measured:

- Sines C4, E4 and G4 on one tick at velocities 0.3, 0.2 and 0.25, in a file at 133 beats per minute: the three pitches are in it at levels 0.3000, 0.2000 and 0.2500, and D4 and C5 at 0.0000.
- That file against the three test tones added up, laid at the sample the tick goes to: no sample differs by more than 1 of 32767, which is the rounding of each file. One sample early or late, samples differ by up to 1040.
- In memory, before rounding, notes together equal each note alone added up exactly, for all four waves at 120 and 133 beats per minute.

Changed:

- The reader gives the notes sorted by start, then pitch, as the design writes them. The same notes in another order in the file give the same samples.
- The usage message says `render` "plays a tune file once through into a WAV file".

Settled:

- The tune file is the format in `DESIGN.md`.
- A tick goes to its nearest sample.

Decided for now:

- Nothing turns a chord down. The master level with headroom is not built, so a note in a chord is as loud as it is alone, and a one-note tune is still its test tone sample for sample.
- At most 16 notes may sound at once, the instrument's 16 voices. A 17th is refused with its line, because the rule for which note gives way is not decided. A note that starts on the tick another ends on does not sound with it.
- The same note written twice is two notes, and twice as loud.

Known limits:

- Three notes at velocity 0.8 can reach 2.4, and everything over full scale is cut flat in the file. The warning says by how much; the cure for now is lower velocities.
- `info` gives one pitch for a whole file, which says little about chords: for `tunes/chords.txt` it is 97.97 Hz, the G2 in the bass.

### Tune files: notes one after another

The start of the tune file and of rendering one. Built after the end-of-day summary below. A tune can hold single notes with gaps between them; chords and most of the patch are not built yet.

Added:

- `minisynth render <tune.txt> <file.wav>` reads a tune file and plays it once through its loop into a WAV file, at 48000 samples per second.
- `src/tune.cpp`: the reader for the format in `DESIGN.md`. It takes the `minisynth 1` line, `tempo`, `bars`, and an `instrument` … `end` block with `osc1_wave`, `amp_attack` and `note <start> <length> <pitch> <velocity>` lines. Blank lines, whole-line comments and indentation are free, and `tempo` and `bars` may come before or after the instrument.
- Every bad line is refused with its number and what was expected, and no WAV file is written: `could not read t.txt: line 5: the pitch of a note must be a name from C0 to B9 such as A4 or C#3 (capital letter, sharps only), not "H4"`.
- `src/render.cpp`: each note is `osc1_wave` at the note's pitch, with its velocity as the height of the wave. It climbs over `amp_attack` and fades out over the last 5 ms of its length. Between notes the file is silent. The file is exactly as long as the loop: 2 bars at 120 beats per minute are 4 seconds.
- `tunes/scale.txt`, a C major scale to try it with.
- `test_tune`, a seventh CTest program, for the reader and for the render in memory, and `render` checks in `test_cli`.

Measured:

- A tune with one note is the test tone of that note sample for sample, followed by silence: `note 0 192 C#3 0.7` at 120 beats per minute with `amp_attack 0.05` against `minisynth <wave> C#3 1 0.7 --attack 0.05`, for all four waves.
- In `tunes/scale.txt` each of the eight notes measures within 0.02 Hz of its pitch, and every note begins and ends on a sample of exactly zero.

Changed:

- The tone, the attack and the fade moved from `src/cli.cpp` to `src/tone.cpp` so the render can use them, and the number reader to `src/number.cpp`. The wave commands write the same bytes as before: 36 files compared, nine of each wave, with and without `--attack`.

Decided for now:

- The 15 knobs the synth cannot play yet are refused by name (`the knob "cutoff" is not built yet`) rather than read and ignored, so a file never sounds different from what it says. The example in `DESIGN.md` is therefore refused, at its `osc2_wave` line.
- Notes that sound together are refused too, naming both lines. A note may start on the tick the one before ends on.
- A file without `osc1_wave` or `amp_attack` gets `saw` and 0.005 seconds, the values in the design's example. `tempo`, `bars` and the instrument must be there.
- The tempo is 20 to 400 beats per minute and may be a fraction. The bars are a whole number from 1 to 64.
- Pitches are the names the wave commands take, `C0` to `B9`.
- Each tick is placed on its nearest sample. At 120 beats per minute a tick is exactly 250 samples.
- A word may be given only once: a second `tempo`, `bars`, `instrument` or knob line is refused.
- `render` takes no options. `--attack` belongs to the wave commands; a tune has `amp_attack`.

Known limits:

- There is no release, so a note is silent by the end of its length and its last 5 ms are the fade. A note shorter than 10 ms fades for the second half of its length.
- An attack longer than a note leaves the note still climbing when it ends.
- The whole tune is held in memory while it is written. The longest, 64 bars at 20 beats per minute, is 768 seconds.
- At a tempo where a tick is not a whole number of samples, notes of the same length in ticks can differ by one sample.
- `info` on a rendered tune gives one pitch, whichever note's is loudest over the file: 349.17 Hz, the F, for `tunes/scale.txt`.

### End of the day

Where things stand after today's work. The entries below, newest first, have the detail.

- Built today: the oscillator with square, saw and triangle beside the sine; note names for the pitch; the attack of the envelope, with `--attack` on the wave commands.
- A rebuild from nothing gives no compiler warnings and all six CTest programs pass: `wav`, `measure`, `envelope`, `note`, `oscillator` and `cli`. The commands in `README.md` all run.
- `FEATURES.md` is brought up to date. The unticked line of measured checks now lists only those still to build.
- Questions that came up and are now listed in `FEATURES.md` under "To decide": the shape of decay and release; whether the test tone keeps its fixed fades once there is a release; how the waves are levelled against each other in the mix; what an oscillator does when osc 2 is pitched past half the sample rate; the range of notes the piano roll and tune file allow.
- Added to "Later": `info` showing how the loudness changes over a file.

### Attack

The start of the envelope: an attack time. Decay, sustain and release are not built yet.

Added:

- `src/envelope.cpp`: an `Envelope` gives one loudness value per sample, from 0 to 1. It starts at 0, climbs in a straight line to reach 1 when the attack time is up, and stays there.
- `--attack <seconds>` on `sine`, `square`, `saw` and `triangle`, from 0.001 to 5 seconds, the range of the attack knob in `DESIGN.md`. The start of the tone follows the envelope in place of the 5 ms fade in: `--attack 0.05` climbs to full loudness over 50 ms. The 5 ms fade out stays.
- The option can go anywhere after the command name. The plain values keep their fixed order around it.
- The line printed after writing a file gives the attack when there is one: `loudness 0.5, attack 0.05 s`.
- `test_envelope`, a sixth CTest program, and attack checks in `test_cli`: the start of a sine sample by sample, and for each wave the loudness measured in 20 ms stretches, which is a tenth of the full level a tenth of the way through the attack, half at halfway, and full from the end of the attack on.

Unchanged:

- Without `--attack` every file is byte for byte what it was. 20 files compared, five of each wave.

Decided for now:

- The attack is a straight line, not the S-curve of the fade in. So `--attack 0.005` is not the same as leaving the option out.
- An option begins with two dashes and takes its value as the next word. `--attack=0.05` is refused, as is any other option and `--attack` given twice.
- The time is in seconds, like the length.

Known limits:

- An attack longer than the tone is allowed. The tone is then still climbing when it ends: a 5 second attack on a 1 second tone peaks at a fifth of its loudness.
- `info` measures the level of the pitch over the whole file, so a tone with a long attack shows a level under its loudness: 0.9763 for a 0.2 second tone at loudness 1 with a 50 ms attack.

### Note names for the pitch

Added:

- The pitch of `sine`, `square`, `saw` and `triangle` can be a note name such as `A4` or `C#3` as well as a number of Hz. `A4` is 440 Hz and gives the same file as `440`, byte for byte.
- A note name is a capital letter A to G, an optional `#`, and an octave from 0 to 9, so the names run from `C0` (16.35 Hz) to `B9` (15804 Hz). Octaves begin at C, and `C4` is middle C. This is the naming `DESIGN.md` gives the tune file.
- `src/note.cpp`: `parse_note` reads a name into a note number (A4 is 69, C4 is 60) and `note_hz` gives the pitch of a number. The tune file reader can use the same two.
- `test_note`, a fifth CTest program, and note-name checks in `test_cli`.

Changed:

- The line printed after writing a file names the note when one was given: `C#3 (138.591 Hz) sine`.
- The usage message says `[pitch]` where it said `[hz]`, and the message for a bad pitch mentions note names. For a note that is too high for the sample rate it also gives the note's pitch in Hz.

Decided for now:

- Names are strict: `a4`, `Bb3`, `E#4` and `C10` are refused, as is anything else that is not one of the twelve names and one octave digit.
- A note is held to the same limit as a number of Hz, below half the sample rate. At 8000 samples per second `B7` is the highest that fits.

### Triangle wave

The oscillator's fourth and last wave.

Added:

- The triangle in `src/oscillator.cpp`. It climbs in a straight line from 0 to +1 over the first quarter of its cycle, comes down to −1 over the middle half, and climbs back to 0 over the last quarter.
- Its corners are band-limited with polyBLAMP, the counterpart of the polyBLEP edge: the two samples around each corner are moved onto a short curve. The design asked for this only for saw and square; see the measurements below for why the triangle has it too.
- `minisynth triangle <file.wav> [hz] [seconds] [loudness] [rate]` writes a triangle, with the same values, defaults, limits and fades as the other waves.
- Triangle checks in `test_oscillator`: away from its corners every sample is the same amount above the one before or the same amount below, no step is ever larger than that, the two halves of a cycle mirror each other, the odd overtones are at 8/(πk)² of its height and the even ones absent, and its false tones are measured against a triangle with plain corners.

Measured, for a 3100 Hz triangle at 48000 samples per second, with levels in dB against the height of the triangle:

| False tone | Plain corners | Band-limited | Below the note |
|---|---|---|---|
| 20100 Hz | −40.0 dB | −51.0 dB | 49 dB |
| 13900 Hz | −43.5 dB | −61.5 dB | 60 dB |
| 7700 Hz | −46.4 dB | −75.9 dB | 74 dB |
| 4700 Hz | −51.0 dB | −93.3 dB | 91 dB |
| 1500 Hz | −48.8 dB | −108.5 dB | 107 dB |

With plain corners the false tones of this note under 10000 Hz would be 45 to 49 dB below it, louder than those of the band-limited square (52 dB and more) and saw.

Changed:

- `DESIGN.md` says the triangle's corners are band-limited as well.
- `tests/test_cli.cpp` runs one set of checks over square, saw and triangle from a table, instead of a copy per wave.

Decided for now:

- The loudness of a triangle is the height its two lines meet at.
- Corners are band-limited with the two-sample polyBLAMP.

Known limits:

- The peak of a triangle is a little under its loudness, because the corners are rounded: by 1.3 to 2.2 times the pitch divided by the sample rate, depending on where the samples fall. At 440 Hz and 48000 samples per second a loudness of 0.5 peaks at 0.4939; at 3100 Hz the peak is 0.914 of the loudness.
- Rounding the corners dulls the top overtones by the same amounts as for the square: 1 dB at 9300 Hz, 3 dB at 15500 Hz.
- `info` gives the pitch of a triangle a level of 8/π² of its loudness: 0.4052 for a loudness of 0.5.

### Saw wave

The oscillator's third wave. Triangle is the one still missing.

Added:

- The saw in `src/oscillator.cpp`. It climbs in a straight line from 0 to +1 over the first half of its cycle, drops to −1, and climbs back to 0 over the second half. The drop is band-limited with the same polyBLEP edge as the square.
- `minisynth saw <file.wav> [hz] [seconds] [loudness] [rate]` writes a saw, with the same values, defaults, limits and fades as `sine` and `square`.
- Saw checks in `test_oscillator`: away from its edge it climbs by the same amount every sample, it has one fall per cycle spread over two samples, every overtone is at 2/(πk) of its height, and its false tones are measured against a saw with a plain edge.

Measured, for a 3100 Hz saw at 48000 samples per second, with levels in dB against the height of the saw:

| False tone | Plain edge | Band-limited | Below the note |
|---|---|---|---|
| 23200 Hz | −22.0 dB | −30.4 dB | 26 dB |
| 20100 Hz | −23.0 dB | −34.0 dB | 30 dB |
| 13900 Hz | −24.7 dB | −42.8 dB | 39 dB |
| 7700 Hz | −26.2 dB | −55.7 dB | 52 dB |
| 4600 Hz | −26.8 dB | −66.1 dB | 62 dB |

Changed:

- The usage message lists the wave commands from one table in `src/cli.cpp`, so it now says "writes that wave" under the three of them.

Decided for now:

- The loudness of a saw is the height its straight line climbs to.
- The saw starts at zero going up like the other waves, which puts its drop in the middle of the cycle.

Known limits:

- The peak of a saw is a little under its loudness, because the band-limited edge rounds off the tips: by about twice the pitch divided by the sample rate. At 440 Hz and 48000 samples per second a loudness of 0.5 peaks at 0.4908; at 3100 Hz the peak is 0.875 of the loudness.
- A saw has even overtones too, so it has twice as many false tones as a square. The one that lands just under half the sample rate is only 8 dB quieter than with a plain edge.
- `info` gives the pitch of a saw a level of 2/π of its loudness: 0.3182 for a loudness of 0.5.

### Square wave

The first piece of the synth engine: an oscillator, with a sine and a square. Saw and triangle are not built yet.

Added:

- `src/oscillator.cpp`: an `Oscillator` gives one sample per call of a wave with a peak of 1 at a fixed pitch. It always starts at the same point in its cycle, rising through zero.
- The square is high for the first half of its cycle and low for the second. Its edges are band-limited with polyBLEP: the two samples around each edge are moved onto a short curve. The flat parts stay at exactly +1 and −1 and nothing overshoots them.
- `minisynth square <file.wav> [hz] [seconds] [loudness] [rate]` writes a square wave. It takes the same values as `sine`, with the same defaults and limits, and gets the same 5 ms fades.
- `test_oscillator`, a fourth CTest program. It measures the pitch of each wave, the two flat levels and mirrored halves of the square, its odd overtones, and its false tones against a square with plain edges.

Measured, for a 3100 Hz square at 48000 samples per second, with levels in dB against the height of the square:

| False tone | Plain edges | Band-limited | Below the note |
|---|---|---|---|
| 20100 Hz | −17.0 dB | −28.0 dB | 30 dB |
| 13900 Hz | −18.7 dB | −36.8 dB | 39 dB |
| 7700 Hz | −20.2 dB | −49.7 dB | 52 dB |
| 4700 Hz | −22.5 dB | −64.8 dB | 67 dB |

Changed:

- `sine` now gets its samples from the oscillator, which steps through the cycle instead of working each sample out from its number. An occasional sample comes out one 16-bit step different from before: 19 of 5.76 million in a 30 second, 19999.9 Hz file at 192000 samples per second. Twelve other files compared were byte for byte the same.

Decided for now:

- Band-limiting is the two-sample polyBLEP. The saw can use the same edge.
- The loudness of a square is the height of its flat parts, so loudness 1 still just fits. At the same loudness a square sounds louder than a sine.

Known limits:

- The false tones nearest the top of the range are the least reduced, as the table shows.
- Smoothing the edges also dulls the top overtones that belong: by 1 dB at 9300 Hz, 3 dB at 15500 Hz and 6 dB at 21700 Hz, at 48000 samples per second.
- Above a quarter of the sample rate the square no longer reaches its loudness: at 20000 Hz and 48000 samples per second the peak is 0.68 of it. Up there only the lowest overtone fits, so it is a sine anyway.
- `info` gives the pitch of a square a level above its peak: 0.6365 for a peak of 0.5. That is the square's lowest overtone, a sine 4/π times as tall as the square.

### Test tone, WAV files and measuring

The first code. minisynth can write a test tone to a WAV file and print a summary of a WAV file. None of the synth engine is built yet.

Added:

- `minisynth sine <file.wav> [hz] [seconds] [loudness] [rate]` writes a sine. Each value is optional and they come in that order.

  | Value | Default | Allowed |
  |---|---|---|
  | Pitch | 440 Hz | above 0, below half the sample rate |
  | Length | 1 second | 0.001 to 600 seconds, rounded to the nearest sample |
  | Loudness | 0.5 | 0 (silent) to 1 (full scale); the peak of the wave |
  | Sample rate | 48000 | a whole number from 8000 to 192000 |

  A value that is not a number or is out of range is refused with a message, and no file is written.
- Every tone fades in over its first 5 ms and out over its last 5 ms along a smooth S-curve, so it neither starts nor stops with a click. The first and last samples are exactly zero, and everything between the fades is untouched.
- `minisynth info <file.wav>` prints the format, the length, the peak, and the strongest pitch with its level. It says so when the pitch is unsure: a silent file, under 10 cycles to measure ("about"), under 2 (not given), or a long file of which only the first 1048576 samples were measured.
- A hand-written WAV writer and reader in `src/wav.cpp`, for 16-bit mono. The writer clips samples outside −1..1. The reader skips chunks it does not need and refuses any other kind of file with a reason.
- The measuring routines from the testing plan in `src/measure.cpp`: `level_at`, how much of one frequency is in a block of samples, and `strongest_frequency`, which finds the loudest one with a hand-written FFT and then narrows it down.
- The command line is handled in `src/cli.cpp`, which the tests call directly.
- The check macro (`tests/check.h`) and three CTest programs: `test_wav`, `test_measure` and `test_cli`. They write files into `scratch/`, read them back by hand, and measure pitch, loudness and the largest step between neighbouring samples.

Decided for now:

- WAV files are 16-bit mono.
- `sine` takes its values in a fixed order, the pitch in Hz, the loudness as 0 to 1.
- The fade is 5 ms, S-shaped and always on.
- The sample rate choice is for the test tone only. The synth engine in `DESIGN.md` stays fixed at 48 kHz.

Known limits:

- The whole tone is held in memory while it is written: 600 seconds at 192000 samples per second takes 680 MB.
- A tone shorter than 10 ms gets two shorter fades that meet in the middle, so it does not reach its full loudness.
- `info` reads only 16-bit mono, and for a sound with several notes "the pitch" is whichever single frequency is loudest.

### Design

Written before any code.

- Added `DESIGN.md`: scope compared with a simple tracker, program structure, the 17-knob patch, the tune file format, and the testing plan.
- Added `FEATURES.md`: checklist of planned features and of design questions still open.
- Decided: one subtractive instrument, one fixed-length loop, note list handed to the audio side by a swap under the SDL audio lock, tune files in ticks and note names, sound tested by measured properties with no reference recordings.
