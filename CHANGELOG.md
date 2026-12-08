# Changelog

## 2026-12-08

### End of the day: saving, and what 1.0 is

Where things stand after the work that came after the end-of-day summary for instruments and the engine further down. The four entries below this one, newest first, have the detail.

The day's work began from a read-through of the code, on the understanding that the program was nearly complete. It was not: the window could neither save nor be heard, 6 of the 18 knobs were built, and the example tune of `DESIGN.md` was refused. So 1.0 was made smaller, and the window was given a way to save.

| Built | What it is | Where it is used |
|---|---|---|
| A tune file writer | `tune_as_text` and `write_tune` in `src/tune.cpp`: the file of a tune, read back as the same tune | Ctrl+S in the window |
| Save from the window | Ctrl+S writes the whole tune back to the file it was opened from | `open` |
| A star in the title | The title ends in ` *` while the notes are not the ones last saved | `open` |
| The version and `--help` | 1.0.0, written once in `CMakeLists.txt`; the help has every command, the tune file and the window | `minisynth` with no arguments, `--help`, `-h` |
| `README.md` | Written afresh: the commands, the tune file line for line, the mouse and keys of the window | |

Where things stand:

- A rebuild from nothing gives no compiler warnings and all thirteen CTest programs pass, twice over, in 13 and 15 seconds. They pass in a build with `-DCMAKE_BUILD_TYPE=Debug` as well, in 70 seconds, 38 of them `test_engine`. Nothing was failing at the end of the day, so nothing was fixed.
- Against a build of the last commit, made for the comparison: the seven tunes in `tunes/` write the same WAV bytes and `render` prints the same lines for them, 20 test tones, five of each wave, are the same bytes, and the big tune is the same bytes, rendered in 3.8 s. That build prints `minisynth` with no arguments and ends `--help` with 2.
- The work is in the folder and not committed, and nothing is tagged 1.0.0.

Decided:

- 1.0 is the renderer and the piano roll as it is. Live playback is dropped, and so are the 12 knobs that are not built.
- An editor has to save: Ctrl+S, and a star in the title for changes that are not saved.
- A save is the whole tune, and writes no line that would change the sound of a tune without it.
- The star goes by the notes against the ones last saved, not by a count of changes.
- The version is written once, and the program prints it.
- No more new features before 1.0.

Found on the way:

- One note is enough to clip a file. A square with its pitch on the cutoff, at a resonance of 1 and a velocity of 0.8, renders at 16.1 times full scale with 57797 samples clipped, and `render` ends with 0 after its warning.
- A note added in the window is loud in an instrument with resonance. One added to the bass of `tunes/duet.txt` at the 0.8 the window gives it, and saved, took the render from a peak of 0.79 of full scale to 1.93.
- The version was written in one place, `CMakeLists.txt`, as 0.1.0, and the program printed none. `--help` was taken for a command that does not exist.
- With only the six knobs that are built, the example tune of `DESIGN.md` clips, at 1.91 of full scale. The example in `README.md` has lower velocities and peaks at 0.70.
- `xdotool key --window … Escape` ends with a `BadWindow` error: the window closes when the key goes down, and the key going up is sent to a window that is gone. `keydown` gives none.

Changed in the design, and now in `DESIGN.md`:

- What the program writes: every knob it has built, `highpass`, `cutoff`, `resonance`, `delay` and `reverb` only where the tune has them, and numbers in the fewest digits that are read back exactly. It had the program always write all 18 knobs.
- Nothing else. It still describes live playback and all 18 knobs.

New in `FEATURES.md` today, besides what the four entries below list:

- Ticked under "To decide": what 1.0 is, what a save writes, what the star goes by, where the version is written, and what a wrong command line prints.
- New under "To decide", open: what becomes of `DESIGN.md`, what the reader says of a dropped knob, whether `render` ends with 0 when the file is clipped, whether `open` ends with 1 when a save failed, what Ctrl+S does in the middle of a drag, where the star goes in the title, and whether there is a `--version`.
- Added to the question of the velocity of a note added with a click: the duet that clipped.
- New under "Later": a check that the example in `README.md` plays, and the `BadWindow` error.
- The file now has 141 items ticked, 85 open and 18 dropped.

Not done, and next for 1.0:

- `DESIGN.md` cut down to what 1.0 is, or marked as the larger design it was.
- The reader's `is not built yet` for a knob that is dropped.
- A commit, and a tag.

Known limits:

- Nobody has heard any of it. Every number above was measured from samples.
- The window makes no sound, shows the first instrument only, has no undo and closes without asking.
- Saving a file that was typed drops its comments.
- Nothing keeps a tune under full scale.

### Live playback and the knobs that are not built, dropped from 1.0

`FEATURES.md` now says what of the design is out of 1.0. Nothing in the program changed.

- 18 items are marked `[-]`, each with a short reason after "Dropped from 1.0:", and the top of the file says what the mark means.
- Live playback, 11 items: the four under Live playback, the play line and hearing the notes from the window, the two checks of live output and of the play line, and three questions under "To decide" that only live playback raises.
- The knobs that are not built, 7 items: the second oscillator, decay and sustain, the envelope amount of the filter, the reader for the other 12 knobs, rendering with the whole instrument, the measured checks for those knobs, and the question of what osc 2 does near half the sample rate.
- The item of measured checks still to build was two things. The checks for the dropped knobs are marked, and those for taking a voice and for headroom are an open item of their own.
- Every other open item is as it was, 78 of them. Among them are some that touch what is dropped: the 18 patch knobs in the window, the master level, the knob defaults and the range of the envelope amount, and the shape of decay and release.

Known limits:

- The reader still says a dropped knob `is not built yet`.
- `DESIGN.md` is unchanged and still describes live playback and all 18 knobs.

### Version 1.0.0, `--help` and the README

The version is 1.0.0, and the program, its help and `README.md` now describe what it does: every command, the tune file and the window.

Changed:

- `CMakeLists.txt` gives the project the version 1.0.0, where it had 0.1.0. That was the only place a version was written, and the program printed none.
- `minisynth` with no arguments prints `minisynth 1.0.0` and `minisynth --help lists the commands`, where it printed `minisynth`. The number comes from `CMakeLists.txt`, so it is written once.
- `minisynth --help` used to be taken for a command that does not exist: it printed the commands on the error output and ended with 2. It now prints the help on the standard output and ends with 0, and so does `-h`.
- The commands printed for a wrong command line no longer describe the mouse in the window, which the help does, and list `--help`.
- `README.md` is written afresh. It began "So far it can only" and was a list of example commands.

Added:

- The help: the version and what the program is, the commands as before, every line of a tune file with its range and what a tune has without it, the rules of the file, and what the mouse and the keys do in the window. The ranges and defaults are printed from the same numbers the reader checks against.
- `README.md`: how to build, a table of the commands and a section on each with its values, ranges and exit codes, the tunes in `tunes/`, the tune file with an example and a table of its lines, the window with a table of the mouse and keys and what saving does, the tests, and where to read more.
- Help checks in `test_cli`, and a tune with every line the help lists that is played.

Measured:

- Every example command in `README.md` was run and wrote its file, and the two that are refused on purpose, a length of 601 seconds and a rate of 7999, ended with 2 and wrote none.
- The example tune in `README.md` renders with no warning and peaks at 0.70 of full scale. As first written, with the velocities of the example in `DESIGN.md`, it peaked at 1.91 and was clipped.
- The widest line of the help is 141 characters, one that was in the commands before. The new sections keep to 114.

Known limits:

- There is no `--version`: the version is in the first line of what `minisynth` and `minisynth --help` print.
- `README.md` describes the six knobs that are built. `DESIGN.md` still describes 18, its example tune is still refused, and it still says "Almost nothing here is built yet"; it and `FEATURES.md` have not been cut down to what 1.0 is.

### A star in the title for changes that are not saved

Nothing in the window said whether its notes were saved, or whether a Ctrl+S had worked. The title now ends in ` *` while there are changes that are not saved.

Added:

- The title is `minisynth - tunes/duet.txt *` while the notes in the window are not the ones that were last saved, or that the tune was opened with if none have been. It is `minisynth - tunes/duet.txt` otherwise.
- The star comes with the first change, also in the middle of a drag, and goes after a save that worked.
- It is the notes that are compared, not a count of changes: deleting a note and adding the same one again, or dragging a note away and back, takes the star away again.
- After a save that failed the star stays.
- Star checks in `test_window`, on the title the window has at each redraw.

Measured, with `xdotool getwindowname` in the window of a copy of `tunes/duet.txt` under `xvfb-run`:

- No star as the window opened. A click that added a note put it there, and Ctrl+S took it away.
- A second note put it back. With the file made read-only, Ctrl+S printed `could not save scratch/duet.txt: the file could not be opened for writing` and the star stayed. With the file writable again, Ctrl+S took it away.
- A right click that deleted the second note put the star back, and a click that added the same note again took it away.

Changed:

- `save_asked` in `WindowEvents` returns whether the tune was saved, and `open` says so to the window.
- The usage text mentions the star.

Known limits:

- The star is at the end of the title, where a long path can push it out of sight on a narrow title bar.
- A save that fails when there were no changes shows nothing in the window. `open` prints the reason.
- The window still closes at once, star or no star.

### Saving from the window with Ctrl+S

The piano roll could add, move, stretch and delete notes, and lost all of it when the window closed. Ctrl+S now writes the tune back to the file it was opened from.

Added:

- A tune file writer: `tune_as_text` and `write_tune` in `src/tune.cpp`. It writes what the reader reads, so the file is read back as the same tune.
  - The tempo and the bars, then `delay` and `reverb` if the tune has them, then each instrument: `osc1_wave`, `amp_attack` and `amp_release` always, `highpass` and `cutoff` only where the instrument has them, `resonance` with its `cutoff`, and the notes sorted by start, then pitch.
  - Every number in the fewest digits that are read back as exactly the same value: 120 as `120`, a third as `0.3333333333333333`.
  - Comments, a byte-order mark and Windows line endings are not kept.
- Pressing S with Ctrl held in the window saves: the notes of the first instrument as they are in the window, and the other instruments, the tempo, the bars, the delay and the reverb as they were read.
- `open` prints `saved tunes/duet.txt: 16 notes in 2 instruments` for each save, and `could not save …` with the reason on the error output when the file cannot be written. The window stays open either way.
- The window itself writes no file. It hands the tune to `open` through `save_asked` in `WindowEvents`.
- Writer checks in `test_tune`, Ctrl+S checks in `test_window`, and saving to a file in `test_cli`.

Measured, with `xdotool` in the window of a copy of `tunes/duet.txt` under `xvfb-run`:

- A click on the pixel 700 across and 150 down printed `added note 504 24 F#3 0.8`. The S key alone then printed nothing and left the file as it was. Ctrl+S printed `saved scratch/duet.txt: 16 notes in 2 instruments`.
- The file then held the nine notes of the bass, the new one between those on ticks 480 and 576, and the seven of the lead, with `reverb 0.8` and the knobs of both instruments, and no comments.
- A second click after the save printed `added note 264 24 A#2 0.8`, and that note was not in the file when the window had closed.
- Each of the seven tunes in `tunes/`, saved as it is, renders to the same WAV bytes as the file that was typed, and saved a second time is the same bytes as the first save.

Changed:

- The line `open` prints when the window is up, and the usage text, mention Ctrl+S.
- `DESIGN.md` had the program always write all 18 knobs, and left open what it writes for an instrument without a `cutoff` or `highpass`. It now says the lines are left out where the tune has none, since each would change the sound, and that numbers are written to be read back exactly.

Decided:

- 1.0 is the smaller scope: the renderer and the piano roll as it is, with no live playback. `DESIGN.md` and `FEATURES.md` have not been cut down to that yet.
- The writer writes no line that would change the sound of a tune without it.
- A save is the whole tune, not only the instrument the window shows.
- A note that is being dragged when Ctrl+S is pressed is saved where it is at that moment.

Known limits, listed in `FEATURES.md` under "To decide":

- Saving a file that was typed drops its comments, without asking. All seven tunes in `tunes/` have comments.
- Nothing in the window shows that there are changes not saved, that a save went through or that it failed. The lines `open` prints are the only sign.
- The window still closes at once, and what was changed since the last save is lost.
- The file is written over in place, so a disk that fills up halfway leaves it cut short.
- Only the notes of the first instrument can be changed, and there is still no undo.

### End of the day: instruments and the engine

Where things stand after the work that came after the end-of-day summary for speed further down. The three entries below this one, newest first, have the detail.

| Built | What it is | Where it is used |
|---|---|---|
| More than one instrument in a tune | Any number of `instrument` … `end` blocks in a tune file, each with its own knobs, notes and 16 voices. They are added up, and the delay and the reverb take the sum | `render`. `open` shows the notes of the first instrument only |
| An engine that makes a tune one block at a time | `Engine` in `src/engine.h`: each call makes the samples that follow those of the call before. The samples are the same, bit for bit, whatever the size of the blocks | `render`, which asks for the whole tune as one block |
| The engine plays round and round | Each pass of the loop begins on the sample the one before ends on, and releases, echoes and the reverb ring on over the start of the next | Nothing yet but the tests. It is for live playback |

Where things stand:

- A rebuild from nothing gives no compiler warnings and all thirteen CTest programs pass, twice over: `wav`, `measure`, `delay`, `envelope`, `filter`, `note`, `oscillator`, `reverb`, `tune`, `engine`, `roll`, `window` and `cli`. They pass in a build with `-DCMAKE_BUILD_TYPE=Debug` as well. Nothing was failing at the end of the day, so nothing was fixed.
- The commands in `README.md` run, the one that clicks and drags under `xvfb-run` included, and its screenshot shows the roll with the note that was added and dragged.
- Against a build of the last commit, made for the comparison: the six tunes that were in `tunes/` then and the big tune write the same WAV bytes and `render` prints the same lines for them, and 20 test tones, five of each wave, are the same bytes. That build refuses `tunes/duet.txt`: `line 37: there is already an instrument on line 15; a tune has only one`.
- `ctest` takes 13 seconds where it took 6, and 67 in a Debug build. `test_engine` is 7 and 37 of those.
- The work is in the folder and not committed.

Decided:

- A tune may have any number of instruments, with 16 voices each.
- The window and the `volume` knob are left for later.
- Round and round, releases, echoes and the reverb ring over into the next pass.
- The notes that ring on from the pass before count against the 16 voices of the next.
- A release that rings past the loop point is stopped by a repeat of its pitch in the next pass, like any repeat.
- How live playback is to be shown to work on this machine, which has no sound card: from the samples and the pixels.
  - The sound: every sample SDL's dummy audio device is handed, kept and compared with the engine's own, over several passes of the loop and while notes are edited.
  - The play line: its column against the sample position, in the picture in memory, at every redraw while playing, and in two screenshots a moment apart.
  - What that cannot show: how it sounds, and whether the line is in step with what is heard on a real card.
- Space is to start and stop playback, and every instrument is to play though the window shows the first.

Found on the way:

- SDL's dummy audio device works on this machine. It opens at 48000 samples per second, asks for 512 samples at a time, and does not keep the time of the clock: it made 2.10 s of sound in 2.00 s. So the play line is to follow the count of samples played.
- Making a tune in blocks costs nothing. The samples of the big tune take 3.5 to 3.8 s with no engine, as one block, and in blocks of 64, 512 or 4096.
- All seven tunes in `tunes/` and the big tune can be played round and round. `tunes/scale.txt` begins its second pass with 0.62 of full scale already sounding, and `tunes/duet.txt` peaks at 0.7958 from its second pass on where its first peaks at 0.7934.
- Two instruments that each fit can clip together: `tunes/duet.txt` peaks at 0.79, its bass alone at 0.57 and its lead alone at 0.38.

Changed in the design, and now in `DESIGN.md`:

- One instrument or several. "No second instrument or tracks" is gone and "No mixer" is in its place. The tune file has a second block in its example.
- The engine fills one block after another, where it took a sample position, and plays once through or round and round.
- Across the loop point: tails ring over, a repeat in the next pass stops a release, and notes that ring over keep their voices.
- Under "Not decided yet": how the window shows a tune with more than one instrument.

New in `FEATURES.md` today, besides what the three entries below list:

- Ticked: a voice that copies what it needs from a note when it starts. The engine's notes do, and play on after the tune is changed or gone.
- Under Speed, ticked: making a tune a block at a time costs nothing, with the times.
- Under Live playback and Window, not built: what the engine still lacks for each line, the play line that follows the samples played, Space, and an option that saves what live playback made to a WAV file.
- Under Testing, not built: the checks that are to show live playback works, as decided above.
- Under "To decide": how far the play line runs ahead of what is heard on a real sound card, and whether the engine itself keeps to 16 voices.
- Under "Later": faster engine tests.

Not built, and next:

- An audio device that asks the engine for its blocks, play and stop, and the play line.
- A changed tune handed to the engine while it plays.
- The other instruments of a tune in the window.

Known limits:

- Nobody has heard any of it. Every number above was measured from samples.
- Nothing plays round and round yet but the tests, and the window makes no sound.
- Instruments are balanced by the velocities of their notes only, and nothing keeps a tune under full scale.

### The engine plays a tune round and round

The second step towards live playback: the engine could play a tune once through, and can now go round its loop for as long as it is asked to. What rings on at the end of a pass sounds over the start of the next. Still no window and no audio device, and `render` plays once through as before.

Added:

- `Engine(tune, Play::Looped)` in `src/engine.h` plays the tune round and round. `Play::Once`, which is what it does when not told, plays it once through.
  - Each pass begins on the sample the one before ends on, a loop later, and plays the notes again from the start of their waves.
  - A release that runs past the end of the loop goes on falling over the start of the next pass.
  - The delay and the reverb run on as if the tune had not come round, so echoes and the tail of the reverb sound in the next pass as well.
  - The first pass begins in silence and is the tune once through, sample for sample. Every later pass begins with the end of the one before still ringing.
  - `loop_length` is how many samples a pass is, so the place in the loop is `position() % loop_length()`.
- A release that rings past the end of the loop is stopped by the first note of its pitch in the next pass, as a repeat stops it within a pass. A note is its own repeat a loop later, so no note rings on for more than a loop and 5 ms. `sounding` and `soundings` in `render.h` are told which way the tune is played.
- `can_play(tune, error, Play::Looped)`: the notes that ring on from the pass before count against the 16 voices of an instrument. A 17th where the end of the loop runs into its start is refused with its line: `line 21: this is the 17th note sounding at once when the loop comes round, counting those still fading out from the pass before`.
- `once_through_samples` in `render.h`: how long a tune is, played once through. The engine no longer has a `length`, since round and round it has none.

Unchanged:

- Every WAV file is the same as before, byte for byte, and `render` prints the same lines: the seven tunes in `tunes/` and the big tune, compared by checksum with the build before this entry.
- `render` asks `can_play` about once through, as it did.

Measured, six passes of each tune round and round in blocks of 512:

- All seven tunes in `tunes/` and the big tune can be played round and round: none has a 17th note where it comes round.
- `tunes/scale.txt` begins its second pass with 0.62 of full scale already sounding: the release of its last note, a C5, over its first.
- `tunes/duet.txt` peaks at 0.7934 in its first pass and at 0.7958 in every pass after it, with the reverb of the pass before under it. The other six tunes peak no higher for going round.
- The big tune: 1920 s of sound in 22.5 s, 85 times as fast as it plays.

Tests, all in `test_engine`:

- The thing to hold the engine against is the loop written out as one long tune and worked out with no engine: every note of every pass in turn, a loop later in each pass, and then the delay and the reverb over the whole row.
- The same 27 tunes as once through, for three passes and a bit: bit for bit in one block, in blocks of 1, 37, 64, 512, 4096 and 48000 samples, in blocks of a different size every time, and in blocks that end on the last sample of a pass, the first of the next and the one after. The first pass of each against the tune once through.
- A release over the loop point: the start of the second pass is, sample for sample, what follows the loop once through, and the third pass is the second.
- Echoes over the loop point: with a delay of 1.5 seconds in a bar of 2, the second echo of a note lands a second into the next pass at exactly a quarter of the note, where the first pass is silent.
- The reverb over the loop point: the start of the second pass is what follows the loop once through, until the note comes round.
- A release stopped by a repeat in the next pass and by itself a loop later, with the samples it is stopped on; what is not stopped; the two no taller than one where the loop comes round.
- The voices round and round: 16 notes on the first beat and one that rings over the loop point, refused; playable with 15, or with a release that is over in time, to the tick.
- The checks were tried against six broken engines and failed on each: the notes of a new pass added up before those ringing on, a release not stopped by a repeat in the next pass, a pass that begins a sample late, echoes that start afresh with each pass, notes that ring over not counted against the voices, and a tail cut off at the loop point.
- A rebuild from nothing gives no compiler warnings and all thirteen CTest programs pass, twice over, and once more in a build with `-DCMAKE_BUILD_TYPE=Debug`.

Decided:

- The notes that ring on from the pass before count against the 16 voices of the next.
- A repeat in the next pass stops a release, like any repeat. Otherwise a tune whose last note is also its first would be twice as tall where it comes round, and a release longer than the loop would pile up on itself.

Changed:

- `DESIGN.md`: the engine plays once through or round and round; a pass begins on the sample the one before ends on; the repeat and the voices across the loop point.
- `FEATURES.md`: looping in the engine and its checks are ticked, and so is the buffer-size check across the loop point.

Now listed in `FEATURES.md` under "To decide":

- Whether the first pass should sound like the later ones. It begins in silence.
- What the window does with a tune that can be played once through but not round and round.
- Whether `render` can play a tune more than once round, so that the loop point can be looked at in a file.

Known limits:

- Nothing plays round and round yet but the tests. `render` plays once, and the window makes no sound.
- The engine does not check the voices itself. A tune that `can_play` refuses is played with more than 16.
- A tune cannot be changed while the engine plays it.
- Every pass starts its notes from the start of their waves, but the echoes and the reverb of all the passes before are under it, so with a delay or a reverb no two passes are the same samples.
- Nobody has heard it.

### An engine that makes a tune one block at a time

The first step towards live playback, which asks for sound a few hundred samples at a time. `render` made a whole tune in one go, each note in turn from its first sample to its last. There is now an engine that makes the next block of any size, and `render` is built on it. No window and no audio device yet.

Added:

- `src/engine.cpp`: an `Engine` is made from a tune, and each call to `fill` makes the samples that follow those of the call before, as many as are asked for.
  - It keeps the notes that sound from one call to the next, each with its own oscillator, envelope and filters, and starts a note in the block its first sample falls in.
  - The delay and the reverb run on from block to block.
  - It takes what it needs from the tune when it is made. The tune can change or be gone afterwards.
  - `position` is how many samples it has made, and `length` how many the tune is played once through.
- `render_tune` is the engine asked for the whole tune as one block.
- `test_engine`, a thirteenth CTest program.

Unchanged:

- Every WAV file is the same as before, byte for byte, and `render` prints the same lines. Compared by checksum with the build before this entry: the seven tunes in `tunes/` and the big tune of `tools/big_tune.py`.
- The speed. Measured in one program on the big tune, 327.8 s of sound, three times over:

| How the samples are made | Time |
|---|---|
| With no engine, as before | 3.5 to 3.7 s |
| The engine, one block | 3.6 to 3.7 s |
| The engine, blocks of 64 | 3.7 to 3.8 s |
| The engine, blocks of 512 | 3.6 to 3.7 s |
| The engine, blocks of 4096 | 3.5 to 3.7 s |

Tests:

- The way `render_tune` made a tune before is kept in `test_engine` as the thing to hold the engine against: every note in turn written into one long row of samples, then the delay and the reverb over the row.
- 27 tunes are tried: the seven in `tunes/`, and tunes with three instruments in each of the four waves, both filters, a note stopped by its repeat, a note cut off at the end of the loop, notes that are not in the order they begin in, with and without a delay and a reverb, 16 notes at once, and tunes with nothing to play.
- For each, the engine's samples are those of the tune made the old way, bit for bit: in one block, from `render_tune`, in blocks of 1, 2, 37, 64, 512, 4096 and 48000 samples, and three times in blocks of a different size every time, from none to 700.
- Blocks that end on the first sample of a note, the first of its release, the sample it is stopped on and its last, and one sample to either side of each.
- A call writes the samples it was asked for and no others; a call for none writes nothing.
- The engine plays on as it should after the tune it was made from is changed and then deleted.
- After the tune the engine goes on: in silence, or with what is left of the echoes and the reverb, which stays under half a step of a 16-bit file.
- The checks were tried against four broken engines and failed on each: notes added up in the order they begin, a release that falls on the first sample of a block missed, a note that begins on the first sample of the next block left out, and a reverb that starts afresh with a short block.
- A rebuild from nothing gives no compiler warnings and all thirteen CTest programs pass, twice over, and once more in a build with `-DCMAKE_BUILD_TYPE=Debug`.

Decided:

- In loop playback a release that runs past the end of the loop rings on over the start of the next pass, and so do the echoes of the delay and the tail of the reverb.

Changed:

- `stop_seconds` is in `render.h`, for the engine to use.
- `DESIGN.md`: the engine fills one block after another, where it took a sample position; the tails that ring over the loop point; the buffer-size check is bit for bit and against the tune worked out with no blocks.
- `FEATURES.md`: the engine and its checks are ticked. Loop playback and the buffer-size check across the loop point stay open.

Known limits:

- The engine plays a tune once through. It does not loop yet, so nothing rings over the loop point.
- It cannot be given a changed tune while it plays. That comes with the window.
- It does not check the 16 voices of an instrument: `can_play` does, for one pass. Whether notes that ring over the loop point count against the voices of the next pass is listed under "To decide".
- Samples are added up in the order the notes are in, so that every block size gives the same bits. The engine keeps the notes that sound in that order.

### More than one instrument in a tune

A tune had one instrument, so everything in it had one sound. A tune file may now have any number of `instrument` … `end` blocks, each with its own knobs and its own notes, and `render` plays them together.

Added:

- A second `instrument` … `end` block in a tune file, and a third, and so on, one after another. `tempo`, `bars`, `delay` and `reverb` stay outside them and are the same for all.
  - A knob may be given once in each block. One that is left out takes its default, not the value another block gave it.
  - `resonance` needs a `cutoff` in its own block: `line 8: "resonance" needs a "cutoff" line in the same instrument: one without a cutoff is not filtered`.
  - A block begins after the `end` of the one before. Knobs and notes between two blocks are refused with their line, as they were before the first.
  - Instruments have no names. They are told apart by their order in the file.
- `render` plays every instrument with its own wave, filters, attack and release, and adds them up. The delay and the reverb take the sum, so all of them are echoed and ring.
- Each instrument has 16 voices of its own. A 17th note sounding at once in one of them is refused with its line, whatever the others play.
- A note is stopped by a repeat of its pitch in its own instrument only. The same pitch in another instrument stops nothing.
- The line `render` prints counts the notes of all instruments and says how many there are when there is more than one: `15 notes in 2 instruments, 2 bars at 110 beats per minute`.
- `tunes/duet.txt`: a bass of saws through a low-pass with resonance and a lead of triangles, with a reverb over both.

Unchanged:

- A tune with one instrument writes the same WAV file as before, byte for byte, and `render` prints the same line for it. Compared by checksum with the build at the last commit: the six tunes that were in `tunes/` and the big tune of `tools/big_tune.py`, which has 4608 notes, both filters, resonance, a delay and a reverb.
- The big tune still renders in 3.8 s.
- The format line is still `minisynth 1`.

Measured, for `tunes/duet.txt`:

- On the fourth beat of the first bar the bass holds an E3 and the lead a D5. The pitch of the bass is at 1.125 times the level of a plain saw of its height and the pitch of the lead at 0.945 times that of a plain triangle. Without the reverb they are at 1.176 and 0.999: the resonance of the bass raises its own pitch and leaves the lead as it is.
- The file peaks at 0.79 of full scale. The bass alone peaks at 0.57 and the lead alone at 0.38.

Changed:

- In the code a `Tune` has a list of `Instrument`s, each with the six knobs that are built and its notes, where the knobs and notes were in the `Tune` itself. `sounding` and `soundings` in `render.h` take the instrument as well as the tune.
- The reader no longer refuses a second instrument. Its message for a resonance without a cutoff now ends `in the same instrument: one without a cutoff is not filtered`.
- For a tune with more than one instrument the message for a 17th note says `sounding at once in its instrument`.
- The clipping warning of `render` names the resonance when any instrument has one.
- `open` shows the notes of the first instrument, and says so for a tune with more: `showing tunes/duet.txt: the first of its 2 instruments, 8 notes`. The window is otherwise as it was.
- `DESIGN.md`: instruments in what the program does, in the structure, in the tune file with a second block in its example, and as a measured check. "No second instrument or tracks" is gone; "No mixer" is in its place.
- `FEATURES.md`: ticked under Sound engine, Files and Testing; "More than one instrument" is gone from "Later".

Tests:

- `test_tune`: the reader on three blocks and on each kind of bad block; two and three instruments together against each alone added up, sample for sample; each with its own wave, filter, release and voices; a repeat in another instrument; the delay and the reverb over three instruments against a delay and a reverb by hand; a file of two against the tune built by hand.
- `test_cli`: a file of two instruments against the files of each alone added up, the warning when two instruments clip a tune that neither clips alone, the 17th note of a second instrument, `open` on the duet, and `tunes/duet.txt`.
- The new checks were tried against five broken versions of the engine and failed on each: a repeat that stops a note of another instrument, the wave of the first instrument for all, the filter of the first for all, only the first instrument played, and only the voices of the first counted.
- About 300 lines of the older tests name the instrument where they named the tune. What they check is as it was.
- A rebuild from nothing gives no compiler warnings and all twelve CTest programs pass, twice over, and once more in a build with `-DCMAKE_BUILD_TYPE=Debug`.

Decided:

- Any number of instruments. Nothing limits them.
- 16 voices for each instrument, not 16 for the tune.
- The window and the `volume` knob are left for later.

Now listed in `FEATURES.md`:

- Not built: the other instruments of a tune in the window. They can be neither seen nor edited there.
- To decide: how the window shows and chooses between instruments, whether instruments get names, how they are balanced against each other, and whether an instrument without notes is kept.

Known limits:

- Instruments are balanced by the velocities of their notes only. `volume` is not built.
- More instruments make a taller tune and nothing turns it down. Two that each fit can clip together, and the warning does not say which is the loud one.
- An error names the line and not the instrument. A tune that was not read from a file has no line, so a 17th note in it is not said to be in any one instrument.
- A build from before this entry refuses a tune with a second instrument: `there is already an instrument on line …; a tune has only one`.
- `open` on a tune with more than one instrument shows the first and no other.
- Nobody has heard it.

### End of the day: speed

No new features: minisynth felt slow on long tunes, in `render` and in the window, and both were measured and then fixed. The two entries below this one have the detail.

| What felt slow | What it was | Outcome |
|---|---|---|
| `render` of a long tune | `CMakeLists.txt` named no build type, so nothing was optimised | Fixed: builds are `Release` unless asked otherwise. The big tune renders in 3.8 s where it took 19, to the same bytes |
| The window on a long tune | Not the size of the tune: a redraw is 5.5 ms for 4608 notes and 5.2 ms for 16. A redraw for every mouse movement, each finished before the next movement was read, left a dragged note behind the pointer | Fixed: the window works through all that is waiting and redraws once. 301 movements at once are 9 or 10 redraws where they were 302, and the note is put down 0.01 s after the last where it was about 1.6 s |

Where things stand:

- A rebuild from nothing gives no compiler warnings and all twelve CTest programs pass, twice over, in 6 seconds where they took 31. Nothing was failing at the end of the day.
- They pass in a build with `-DCMAKE_BUILD_TYPE=Debug` as well, which is the build as it was before today.
- The six example tunes and the big tune write the same WAV bytes as at the start of the day.
- The work is in the folder and not committed.

Decided:

- Link-time optimisation stays off for now, though it was measured.
- The big tune generator is kept, in `tools/`, and stays in Python.

Changed in the design, and now in `DESIGN.md`:

- The window redraws once for everything that is waiting, under Structure.

New in `FEATURES.md`:

- A section Speed, ticked: the optimised build, `tools/big_tune.py`, and the dragged note that keeps up.
- Ticked under Window and under Testing: the redraw once for all that is waiting, and its checks.
- Gone from "Later, not planned now": faster tests, which the optimised build gave.
- New under "Later, not planned now", each with what was measured:
  - Link-time optimisation: making the samples of the big tune goes from 3.47 s to 2.08 s, with the same bytes.
  - A faster note loop: where the 3.5 s go now. Oscillators 1.3 s, the two filters 1.2 s, the envelope 0.5 to 0.75 s; the reverb, the delay and writing the file are 0.35 s together.
  - Redrawing less of the window: 4.7 of the 5.5 ms of a redraw are the copy into the window, which is not measured on a real screen.
  - The line `XIO: fatal IO error` at the end of the screenshot command in `README.md`, which was there before today's changes.

### The window redraws once for all the mouse movements that are waiting

A note dragged in the window fell behind the pointer.

What was wrong:

- The window redrew for every mouse movement that changed the note, and read the next movement only when that was done.
- One redraw takes about 5.5 ms under `xvfb-run`: 0.85 ms to draw the roll of a 4608 note tune into memory and 4.7 ms to copy the picture into the window. It is 5.2 ms for a tune of 16 notes, so the size of the tune hardly matters.
- A mouse can report faster than that. 301 movements that arrived within 0.05 s took 1.7 s to work through, with 302 redraws.

Fixed:

- The window works through every click and movement that is waiting, changing the notes as before, and then redraws once if any of them changed what it shows.
- The picture in memory is drawn then too, not at each change.
- `open` prints the line for a note that was added or deleted just before the window shows it, not just after.

Measured in `minisynth open` on the 4608 note tune of `tools/big_tune.py`, dragging a note up and down a row with `xdotool`:

| 301 movements | Before | After |
|---|---|---|
| All at once, in 0.05 s: redraws | 302 | 9 or 10 |
| All at once: the note put down after the last movement | about 1.6 s | 0.01 s |
| One about every 2 ms, over 0.56 s: redraws | | 91 |
| One about every 2 ms: the note put down after the last movement | | 0.003 s |

New in `window.h`: `WindowEvents::redrawn`, told each time the window has been redrawn after it opened. The tests count with it.

Tests: in `test_window`, 480 movements of a dragged note that are waiting when the window opens are one redraw and leave the note where the last one put it; a click that comes after a redraw gets a redraw of its own; movements that change nothing get none. The first fails without the fix. All twelve CTest programs pass, and the `xvfb-run` command in `README.md` adds and drags its note as before.

Not measured: a real screen. Copying the picture into the window is most of a redraw here, and that part depends on the screen.

### Builds are optimised unless asked otherwise

Rendering felt slow on long tunes. `CMakeLists.txt` named no build type, so `cmake -S . -B build -G Ninja` gave the compiler no optimisation flag at all.

Changed:

- With no build type given, `CMakeLists.txt` now picks `Release` (`-O3 -DNDEBUG`). A `build/` folder made before the change switches over the next time it is configured.
- `-DCMAKE_BUILD_TYPE=Debug` still gives a build with no optimisation, for a debugger.

Measured, on a tune made for it: 64 bars at 48 beats per minute, 4608 notes, about 15 voices sounding throughout, both filters, resonance, a delay and a reverb, 327.8 s of sound. `tools/big_tune.py` writes it, the same every time, so it can be measured again; `README.md` has the commands. It needs Python 3, which is on this machine but not in `LIBRARIES.md`.

| | Before | After |
|---|---|---|
| `render` of that tune | 19 s | 3.8 s |
| `ctest --test-dir build` | 31 s | 6.3 s |

Before, 17.4 s of the 19 were spent making the samples and 1.5 s writing the file. No source file changed.

Checked:

- The WAV files are the same bytes as before, by checksum: the six tunes in `tunes/`, the big tune, and five test tones of each of the four waves, 27 files.
- A rebuild gives no compiler warnings and all twelve CTest programs pass.

### End of the day: bug round

No new features: minisynth was used on real tunes and what was off was looked into. Four reports, of which two were bugs and are fixed. The two entries below this one have the detail of the fixes.

| Report | What it was | Outcome |
|---|---|---|
| A sharp jump where the same note starts a second time | The first note rang on in its release under the second, exactly in step with it, and the two clipped | Fixed: a repeated note stops the release of the one before |
| A 4 bar tune at 125 beats per minute is 7.98 s long, not 7.68 | The 0.3 s release of the last note after the loop, as designed. Every note starts on its beat | Nothing changed; `render` is left as it is |
| A tune typed in another editor is refused on line 1 | A UTF-8 byte-order mark before `minisynth 1`, not the Windows line endings | Fixed: the reader skips the mark |
| A render stops dead while the echoes of a delay are still going | Not reproduced in about 1300 renders with feedbacks up to 0.9: every one ends in silence. The file came from an old build | Nothing changed |

Where things stand:

- A rebuild from nothing gives no compiler warnings and all twelve CTest programs pass, twice over. Nothing was failing at the end of the day.
- The commands in `README.md` run, the one that clicks and drags under `xvfb-run` included.
- The work is in the folder and not committed.
- Of the six example tunes only `tunes/chords.txt` sounds different, for 0.3 seconds, where its second chord repeats the C4 of the first. The other five write the same bytes as at the last commit.

Decided:

- A note still held when the same pitch starts again is left alone, so notes written to overlap on purpose stay as written. Only a release is stopped.
- `render` keeps the release tail after the loop.

Changed in the design, and now in `DESIGN.md`:

- A repeated note stops the one before, under the fixed choices of the patch and as a measured check.
- A byte-order mark before the format line is skipped. It and Windows line endings will not be written back when the program saves.

New in `FEATURES.md`:

- Ticked, with their checks: the repeated note, and the byte-order mark.
- Under "To decide":
  - How fast a stopped note falls silent. With a slow attack there is a dip between the two notes.
  - Whether a stopped note hands its voice to the note that stops it. It keeps it for 5 ms, so with all 16 voices sounding a repeat is refused.
  - What the reader says about a UTF-16 file or one with old Mac line endings. Both get the same message about line 1, which does not say what is wrong.
  - Whether anything but the line `render` prints tells the loop apart from what rings out after it. `info` knows only the file.
  - Whether `minisynth` says which build it is.
- The line on how long echoes are played now has what was measured: tunes up to 4.6 times full scale end at 0, and one made 3179 times full scale on purpose ends at 325 of 32767.

### Bug round: a tune file that begins with a byte-order mark

A tune typed in another editor was refused with `line 1: a tune file begins with the line "minisynth 1"`, though its first line was exactly that.

What was wrong:

- The editor had saved the file as UTF-8 with a byte-order mark: the three bytes `ef bb bf` before the first letter, which no editor shows. The reader took them as part of the first word.
- The Windows line endings of the same file were not the cause. They were already read, and a tune with them renders to the same bytes.

Fixed:

- The reader skips a UTF-8 byte-order mark at the very start of a tune file. `render` and `open` both read through it.
- Only one, and only there: a second one, one after a space or one on a later line is refused as before.
- Lines are counted as without it, so errors name the same lines.

Tests: byte-order mark checks in `test_tune`, and in `test_cli` a tune with the mark and Windows line endings that renders to the same WAV bytes as the tune without. They fail without the fix.

Known limits, listed in `FEATURES.md` under "To decide":

- A UTF-16 file, which Windows editors call "Unicode", and a file with old Mac line endings are still refused with the same message about line 1, which does not say what is wrong.
- The mark is not written back: the program does not write tune files yet, and `DESIGN.md` now says it will not keep the mark or Windows line endings when it does.

### Bug round: a repeated note stops the one before

The first bug from using minisynth on real tunes. The same note twice in a row, A3 for a beat and A3 again on the next, came out up to twice as tall as one note and clipped.

What was wrong:

- The first A3 rang on in its 0.3 second release under the second, and the two were added up like any notes that sound together.
- Every oscillator starts at the same point in its cycle, and a beat of A3 at 120 beats per minute is exactly 110 cycles. So the two were exactly in step and added to twice the height within the 5 ms attack.
- At a velocity of 0.8 the tune reached 1.56 of full scale and 2235 samples were clipped, from 2 ms after the second note began. The drop of the saw became a single step from one end of the range to the other.
- There was no jump on the sample the second note starts on, before or after the fix.

Fixed:

- A note that starts while an earlier note of the same pitch is in its release now stops it, as a tracker would. The earlier one falls silent in a straight line from the level it has reached, over the attack time or 5 ms, whichever is shorter.
- The new note climbs no faster than the old one falls, so the two are never louder than one note.
- Only a release is stopped. A note that is still held when the same pitch starts again sounds on, and so does the same note written twice on one tick.
- A release that would be over as soon as the stop would be is left to finish.
- A stopped note gives its voice up once it is silent, so 17 repeats in a row with long releases can be played where the 17th was refused.
- `Envelope::stop` in `src/envelope.cpp` is the fall; `sounding` in `src/render.cpp` works out which notes are stopped and where.

Measured, for the two A3s at 0.8 with the default saw, attack and release:

| | Before | After |
|---|---|---|
| Peak | 1.56 of full scale, clipped | 0.79, no warning |
| Largest step in the 62 ms after the second note starts | 65534 | 38971, as in the first note |
| The first note is silent | 14400 samples after the second starts | 240 samples after |

The tests check the same for all four waves, in step at 120 beats per minute and out of step at 97.

Changed in the example tunes:

- `tunes/chords.txt` sounds different for 0.3 seconds: its second chord repeats the C4 of the first, which is now stopped there. Its peak is unchanged at 0.56. Its comment says so.
- The other five tunes write the same bytes as before.

Tests: repeated note checks in `test_tune`, stop checks in `test_envelope`, and in `test_cli` a repeated note in a file with no clipping warning. The check there that a note under the release of another can clip now uses two pitches. All twelve CTest programs pass after a rebuild from nothing with no compiler warnings.

Decided: a note that is still held is left alone, so notes written to overlap on purpose stay as written. One that starts a tick before an earlier one of the same pitch ends therefore does not stop it, and the earlier release then rings under it as before.

Known limits, listed in `FEATURES.md` under "To decide":

- With a slow attack there is a dip between the two notes: the old one is gone in 5 ms and the new one is still climbing.
- A stopped note keeps its voice for the 5 ms it takes to fall silent, so with all 16 voices sounding a repeat is still refused as the 17th.

## 2026-12-07

### End of the day: filters and effects

Where things stand after the filter and effect work, which came after the end-of-day summary for the window further down. The five entries below this one, newest first, have the detail.

- Built: a low-pass filter with a cutoff and resonance, a high-pass filter, a delay and a simple reverb. All are set in the tune file, and a tune without their lines plays as it did.
- The work is in the folder and not committed.
- A rebuild from nothing gives no compiler warnings and all twelve CTest programs pass, twice over: `wav`, `measure`, `delay`, `envelope`, `filter`, `note`, `oscillator`, `reverb`, `tune`, `roll`, `window` and `cli`. Nothing was failing, so nothing was fixed. The commands in `README.md` all run, the one that clicks and drags under `xvfb-run` included, and `open` shows each of the four new tunes.
- The wave commands and the two older tunes write the same bytes as at the last commit: 22 files compared, five of each wave and `scale.txt` and `chords.txt`.
- `FEATURES.md` is brought up to date. What is built was ticked as it was built, with its checks; what follows is new today.

The lines a tune file can now have:

| Line | Where | What it does | Without it |
|---|---|---|---|
| `cutoff <Hz>`, 20 to 18000 | in the instrument | low-pass, 12 dB per octave, one for each note | no low-pass |
| `resonance <0 to 1>` | in the instrument, needs `cutoff` | a peak just under the cutoff, 24 dB tall at 1 | 0, no peak |
| `highpass <Hz>`, 20 to 18000 | in the instrument | high-pass, 12 dB per octave, one for each note, before the low-pass | no high-pass |
| `delay <seconds> <feedback>`, 0.001 to 2 and 0 to 0.9 | outside the instrument | echoes of the whole tune, each at the feedback times the one before | no echoes |
| `reverb <seconds>`, 0.2 to 10 | outside the instrument | a tail after the whole tune and its echoes that takes that long to fall by 60 dB | no reverb |

What was measured, in short:

- Low-pass: 3.01 dB down at the cutoff, with the cutoff anywhere from 20 to 18000 Hz, and about 12 dB more for each octave over it.
- Resonance: the top of the peak is 2.4 dB up for each tenth of the knob, 24.00 dB at 1.
- High-pass: a saw three octaves under the cutoff loses 36.1 dB at its pitch and 10.7 dB of its loudness; one on the cutoff loses 3.0 dB and 1.7 dB.
- Delay: with `delay 0.25 0.5` the echoes of a short note land every 12000 samples, each 6.02 dB under the one before, and 16 are played.
- Reverb: the tail of a short note takes between 90% and 102% of the time asked for to fall by 60 dB, at seven times from 0.2 to 10 seconds.

Four tunes were added to try them with: `tunes/bass.txt` for the low-pass and resonance, `tunes/octaves.txt` for the high-pass, `tunes/echo.txt` for the delay and `tunes/room.txt` for the reverb.

Settled:

- A tune without a `cutoff` line is not filtered at all.
- The resonance peak is 24 dB with the knob all the way up.
- The high-pass line is called `highpass`.
- The time of the delay is in seconds.
- The reverb time is from 0.2 to 10 seconds.

Changed in the design, and now in `DESIGN.md`:

- The high-pass is an 18th knob. The design had one filter and 17 knobs.
- The delay and the reverb. The design had no effects.
- A tune without a `cutoff` line has no low-pass, where the design gave every missing knob a default.

What we ran into: clipping. Everything built today can make a tune taller than its velocities, nothing turns it down, and `render` writes the file clipped with a warning. Measured:

| What | How much taller |
|---|---|
| Resonance, a saw at velocity 0.5 with the cutoff on its 8th overtone | peaks at 0.49 with none, 1.11 at 0.5, 1.57 at 1 |
| Resonance of 1, a note whose pitch sits on the cutoff | a sine 15.8 times its height, a square 20.2, a saw 10.1, a triangle 12.8 |
| High-pass | a saw up to 2.0 times its height, a square up to 2.4, though both are quieter |
| Delay, `tunes/scale.txt` with `delay 0.25 0.5` | 1.34 of full scale, from 0.90 |
| Delay, a sound that never stops at a feedback of 0.9 | 10 times its level |
| Reverb, `tunes/scale.txt` | 0.96 with `reverb 2`, 1.06 with `reverb 10` |
| Reverb of 10 seconds, a square held on the worst pitch | 8.7 times its height |

- They multiply: a resonant note is echoed, and the echoes ring.
- The master level in the design was meant to make room for 16 voices. It will not cover a note that is 20 times its height.
- `tunes/bass.txt` and `tunes/octaves.txt` have velocities of 0.4 to stay under full scale.
- `FEATURES.md` has this as a line under "Sound engine" and, with what could be done about it, under "To decide".

Other questions that came up and are now listed in `FEATURES.md` under "To decide":

- What the tune file writer writes for a tune without a `cutoff`, `highpass`, `delay` or `reverb` line. The design has it always write every knob.
- Whether the cutoffs follow the pitch of a note. They are the same for every note.
- Whether the delay and the reverb get a level of their own. The first echo is at the feedback times the sound, and the reverb is at a fixed level.
- Whether the reverb stays this simple, and whether the high-pass stays as plain as it is.
- How long echoes and tails are played in a render, and what becomes of them in loop playback.
- What a tune with a cutoff and no `resonance` line gets: 0 for now, where the design's example has 0.3.
- The ranges of the delay.

Not built, and now listed in `FEATURES.md`:

- A clipping warning that says what made the tune too tall. It names the resonance, the delay and the reverb whenever the tune has them, whichever it was, never names the high-pass, and says "the notes add up to" when one note alone is clipped.
- The delay and the reverb in the window. `open` shows the notes of a tune and nothing of its filters or effects.
- A check that the low-pass stays stable while its cutoff moves. Nothing moves it yet.

Added to "Later": `info` showing how bright a file is and how long it takes to die away, a reverb that sounds less simple, and faster tests.

Known limits:

- Nobody has heard any of it. Every number above was measured from samples.
- CTest takes 30 seconds, where it took 12 before the filters.
- A high feedback or a long reverb makes a long file: `delay 2 0.9` runs on for 254 seconds after the last note.

### Reverb

A second effect: a simple reverb for the whole tune, set in the tune file with how long it rings.

Added:

- `reverb <seconds>` in a tune file, outside the instrument like `delay`: `reverb 2`. The value is how long the reverb rings, 0.2 to 10 seconds: the time its tail takes to fall by 60 dB, to a thousandth, once a sound has stopped. A bad value is refused with its line: `line 4: the time of a reverb must be a number of seconds from 0.2 to 10, not "11"`.
- `src/reverb.cpp`: a `Reverb` takes one sample in and gives one out, the sample that went in plus a tail. It is built the way Schroeder's first reverbs were:
  - The sound goes into four delays of 29.7, 37.1, 41.1 and 43.7 ms that each feed back into themselves, and their echoes are added up. Each feeds back just so much that its echoes fall by 60 dB over the reverb time.
  - Two all-pass delays of 5.0 and 1.7 ms after them break each echo into several.
  - The tail is added to the sound at a quarter of what the delays give.
- The reverb takes what comes out of the delay, so echoes ring too. It takes none of the 16 voices.
- The tail rings out after the last note or echo. It is played for twice the reverb time, by when it is 120 dB down and the file ends in silence. The line `render` prints says so: `4.175 s with 0.175 s of release and reverb after the loop`.
- `seconds_to_fall` in `src/measure.cpp`: how long a sound takes to fall by a number of dB from a given sample on. It adds up everything still to come from each moment, which falls smoothly where the tail itself flutters. `test_measure` checks it on a tone that falls by 60 dB a second.
- `tunes/room.txt`: one short note with `reverb 2`.
- `test_reverb`, a twelfth CTest program, for the reverb alone. Reverb checks in `test_tune` and `test_cli`.

Measured, for the note of `tunes/room.txt`: a saw on A4 at velocity 0.5 that is over after 0.175 seconds. The times are from the end of the note to where what is still to come has fallen that far:

| `reverb` | 20 dB down after | 40 dB down after | 60 dB down after | Of the time asked for |
|---|---|---|---|---|
| 0.2 | 0.057 s | 0.124 s | 0.194 s | 97% |
| 0.5 | 0.155 s | 0.311 s | 0.450 s | 90% |
| 1 | 0.293 s | 0.572 s | 0.954 s | 95% |
| 2 | 0.515 s | 1.372 s | 1.909 s | 95% |
| 3 | 1.009 s | 1.869 s | 3.055 s | 102% |
| 5 | 1.653 s | 3.284 s | 4.911 s | 98% |
| 10 | 3.277 s | 6.549 s | 9.854 s | 99% |

- So the tail of a short note takes the time asked for to within a tenth, and mostly a little under it.
- In the WAV file of `tunes/room.txt` the same measurement gives 1.912 seconds, against 1.909 before the file is rounded.
- It does not fall evenly. With `reverb 2`, the loudness of the tail in stretches of a tenth of a second, against the first tenth after the note: 7.8 dB down after 0.25 s, 18.9 dB after 0.5 s, 28.9 dB after 0.75 s, 31.1 dB after 1 s, 37.3 dB after 1.25 s, 44.6 dB after 1.5 s, 52.8 dB after 1.75 s and 63.5 dB after 2 s. An even fall would be 7.5 dB every quarter of a second.
- The tail of one sample of sound, with nothing to flutter against, falls evenly: 15 dB in each quarter of the time, and 60 dB in the time asked for and 0.03 seconds, at 0.2, 0.5, 1, 2, 5 and 10 seconds. The 0.03 seconds is the wait before the tail begins.
- The note itself is untouched for its first 1427 samples, 29.7 ms, which is when the shortest delay first comes round.
- The tail starts out 20.7 dB under the note with `reverb 0.2`, 12.1 dB under it with `reverb 2` and 10.4 dB under it with `reverb 10`. The note peaks at 0.601 with `reverb 2`, against 0.491 without: the start of its tail lands on the rest of it.

Unchanged:

- Tunes without a `reverb` line, and the wave commands: 25 files compared with the build before this entry, byte for byte. They are the five tunes that were in `tunes/` and 20 tunes with filters, with and without a delay, in all four waves.

Changed:

- The line `render` prints says `of release and reverb after the loop`, or `of release, echoes and reverb` for a tune with a delay as well.
- The clipping warning of `render` ends `or the time of the reverb` when the tune has one.
- `DESIGN.md` has the reverb: in what the program does, in the tune file with its meaning, and as a measured check.

Settled:

- The time of the delay is in seconds.

Decided for now:

- One value, the time. The level of the reverb is fixed.
- The time is from 0.2 to 10 seconds. Under 0.2 the tail cannot be made as short as asked, because the two all-pass delays alone ring for 0.1 seconds.
- The delay comes before the reverb.
- The tail is played for twice the reverb time in a render.
- A tune without the line has no reverb.

Known limits:

- It is a simple reverb and sounds like one. With only four delays the tail of a short note flutters, as the measurements show, and has a tone of its own. It is as bright at its end as at its start, where a room loses the high part first.
- A note that is held builds the reverb up, the more the longer the time, and nothing turns the tune down. `tunes/scale.txt` peaks at 0.896 of full scale, at 0.958 with `reverb 2`, and with `reverb 10` it reaches 1.058 and is clipped. The warning names the reverb.
- Worst is a held note on a pitch that one of the four delays rings at. The tallest found is a square at 134.6 Hz, five cycles to one trip round the 37.1 ms delay: 8.7 times its height after 20 seconds at `reverb 10`. At `reverb 2` the tallest found is 3.0 times, and at `reverb 0.2` 1.4 times.
- A long time makes a long file: `reverb 10` adds 20 seconds after the last note.
- The tail runs on after the loop and does not come round to its start, like a release and the echoes.
- `seconds_to_fall` needs samples that go on until the sound has died away. From samples that stop while it still sounds, the fall comes out too short.
- Nobody has heard it.

### Delay

The first effect, which the design did not have: a delay for the whole tune, set in the tune file with a time and a feedback amount. Everything the tune plays comes back as echoes.

Added:

- `delay <seconds> <feedback>` in a tune file, outside the instrument, beside `tempo` and `bars`: `delay 0.25 0.5`.
  - The time is from a sound to its echo and from each echo to the next, 0.001 to 2 seconds. It goes to its nearest sample.
  - The feedback is 0 to 0.9. The first echo is at the feedback times the level of the sound, and each one after at the feedback times the level of the one before. So every echo is quieter than the last by the same number of dB: 6.02 dB at a feedback of 0.5.
  - A bad value is refused with its line: `line 4: the feedback of a delay must be a number from 0 to 0.9, not "0.95"`.
- `src/delay.cpp`: a `Delay` takes one sample in and gives one out, the sample that went in plus the feedback times the sample that came out one delay time before.
- The delay takes the notes of the tune added up, after their filters and envelopes. Echoes add to whatever is sounding when they land, and they take none of the 16 voices.
- The echoes ring out after the last note. They are played until those still to come, added up, are under half a step of a 16-bit file for a sound at full scale; the file ends there, in silence. The line `render` prints says so: `4.175 s with 0.175 s of release and echoes after the loop`.
- `tunes/echo.txt`: one short note with `delay 0.25 0.5`.
- `test_delay`, an eleventh CTest program, for the delay alone. Delay checks in `test_tune` and `test_cli`.

Measured, for `tunes/echo.txt`: a saw on A4 at velocity 0.5 that starts at sample 0 and is over after 8400 samples, 0.175 seconds, with `delay 0.25 0.5`. A quarter of a second is 12000 samples:

| Echo | Lands at | Its level against the note | Its tallest sample in the WAV file |
|---|---|---|---|
| the note | 0 s, sample 0 | 0 dB | 16083 |
| 1 | 0.25 s, sample 12000 | −6.02 dB | 8042 |
| 2 | 0.5 s, sample 24000 | −12.04 dB | 4021 |
| 3 | 0.75 s, sample 36000 | −18.06 dB | 2010 |
| 4 | 1 s, sample 48000 | −24.08 dB | 1005 |
| 5 | 1.25 s, sample 60000 | −30.10 dB | 503 |
| 6 | 1.5 s, sample 72000 | −36.12 dB | 251 |
| 7 | 1.75 s, sample 84000 | −42.14 dB | 126 |
| 8 | 2 s, sample 96000 | −48.16 dB | 63 |
| 9 | 2.25 s, sample 108000 | −54.19 dB | 31 |
| 10 | 2.5 s, sample 120000 | −60.21 dB | 16 |
| 11 | 2.75 s, sample 132000 | −66.23 dB | 8 |
| 12 | 3 s, sample 144000 | −72.25 dB | 4 |
| 13 | 3.25 s, sample 156000 | −78.27 dB | 2 |
| 14 | 3.5 s, sample 168000 | −84.29 dB | 1 |
| 15 | 3.75 s, sample 180000 | −90.31 dB | 0 |
| 16 | 4 s, sample 192000 | −96.33 dB | 0 |

- Before the file is rounded, every echo is the note again sample for sample, half as tall as the one before, and begins exactly 12000 samples after the one before began. The levels are of the pitch, 440 Hz, measured in each echo, and the tallest sample of each echo falls by the same 6.02 dB.
- Between the note and each echo there are 3600 samples of silence.
- 16 echoes are played. The 15th and 16th are under half a sample value in the file, which ends with the 16th, at 200400 samples, 4.175 seconds.

What other feedbacks give, each echo against the one before, and how many echoes are played:

| Feedback | Each echo is quieter by | Echoes played |
|---|---|---|
| 0.1 | 20.00 dB | 4 |
| 0.25 | 12.04 dB | 8 |
| 0.5 | 6.02 dB | 16 |
| 0.7 | 3.10 dB | 34 |
| 0.8 | 1.94 dB | 56 |
| 0.9 | 0.92 dB | 127 |

Unchanged:

- Tunes without a `delay` line, and the wave commands: 24 files compared with the build before this entry, byte for byte. They are `scale.txt`, `chords.txt`, `bass.txt`, `octaves.txt` and 20 tunes with and without the filters in all four waves.
- A `delay` with a feedback of 0 is the tune without a delay, sample for sample.

Changed:

- The line `render` prints says `of release and echoes after the loop` for a tune with a delay.
- The clipping warning of `render` ends `or the feedback of the delay` when the tune has one.
- `DESIGN.md` has the delay: in what the program does, in the tune file with its meaning, and as a measured check. "No effects chain" now says the one delay is all.

Settled:

- The high-pass line is called `highpass`.

Decided for now:

- The time is in seconds, like the envelope times, and does not follow the tempo. An eighth at 120 beats per minute is written `0.25`.
- There are two values and no third for the level of the echoes: the first echo is at the feedback times the sound.
- The line is outside the instrument. The delay belongs to the tune and echoes all of it.
- The time goes up to 2 seconds and the feedback to 0.9.
- A tune without the line has no echoes.

Known limits:

- Echoes add to the notes they land on and nothing turns the tune down, so a tune that fitted can clip once it has a delay. `tunes/scale.txt` peaks at 0.90 of full scale; with `delay 0.25 0.5` it reaches 1.34 and 189 samples are clipped. A sound that never stops is built up to 10 times its level at a feedback of 0.9. The warning names the feedback.
- A high feedback makes a long file. With `delay 2 0.9` the echoes go on for 254 seconds after the last note: `tunes/scale.txt` becomes 258.1 seconds and 24.8 MB, and takes 1.8 seconds and 80 MB of memory to render.
- The echoes run on after the loop and do not come round to its start, like a release.
- With a delay time shorter than a cycle of a note the echoes are not heard apart: they change the tone of the note instead.
- `info` gives one pitch and level for the whole file, which says nothing about the echoes. They were measured in the tests.
- Nobody has heard it.

### High-pass filter

A second filter, which the design did not have: a high-pass with a cutoff, on its own line in the tune file. It takes the low part off a sound where the low-pass takes the high part off.

Added:

- `highpass <Hz>` in the instrument of a tune file, from 20 to 18000 Hz. A value outside that is refused with its line: `line 5: highpass must be a number of Hz from 20 to 18000, not "19000"`.
- `HighPass` in `src/filter.cpp`: what lies over the cutoff passes at its level, the cutoff itself is 3 dB down, and each octave under it is 12 dB further down. It is the low-pass turned over, with no resonance.
- In a tune with a `highpass` line every note has a high-pass of its own, which starts from silence when the note does. The wave goes through the high-pass, then through the low-pass if the tune has a `cutoff`, then through the amp envelope.
- The line needs no `cutoff` line and a `cutoff` line needs no `highpass`: a tune may have either, both or neither. The high-pass may be set above the low-pass, which leaves little.
- `tunes/octaves.txt`: the note A as a saw in six octaves, from A0 to A5, with `highpass 220`, the pitch of the fourth.
- High-pass checks in `test_filter`, `test_tune` and `test_cli`.

Measured, for the note A as a saw in six octaves at velocity 0.5, each alone in a tune with `highpass 220`, against the same tune without the line. "Loudness" is the level of the whole note, all its overtones together:

| Note | Its pitch | 2nd overtone | 4th overtone | 8th overtone | Loudness | The note peaks at |
|---|---|---|---|---|---|---|
| A0, 27.5 Hz | −36.13 dB | −24.10 dB | −12.31 dB | −3.01 dB | −10.73 dB | 0.960, from 0.499 |
| A1, 55 Hz | −24.10 dB | −12.31 dB | −3.01 dB | −0.26 dB | −7.79 dB | 0.960, from 0.499 |
| A2, 110 Hz | −12.31 dB | −3.01 dB | −0.26 dB | −0.02 dB | −4.77 dB | 0.960, from 0.498 |
| A3, 220 Hz | −3.01 dB | −0.26 dB | −0.02 dB | 0.00 dB | −1.66 dB | 0.968, from 0.495 |
| A4, 440 Hz | −0.26 dB | −0.02 dB | 0.00 dB | 0.00 dB | −0.17 dB | 0.819, from 0.491 |
| A5, 880 Hz | −0.02 dB | 0.00 dB | 0.00 dB | 0.00 dB | −0.01 dB | 0.643, from 0.482 |

- A note under the cutoff loses 12 dB of its pitch for every octave it is under, and keeps every overtone that lies over the cutoff. So it gets thinner rather than silent: A0, three octaves under, has lost 36 dB of its pitch and 10.7 dB of its loudness.
- In the WAV file of `tunes/octaves.txt`, at velocity 0.4, the pitches of the six notes are at 0.0040, 0.0159, 0.0618, 0.1801, 0.2470 and 0.2539 of full scale. Without the `highpass` line each is between 0.2544 and 0.2547.
- Sines through a high-pass at 220 Hz come out 48.17 dB down at 13.75 Hz, 36.13 dB at 27.5 Hz, 24.10 dB at 55 Hz, 12.31 dB at 110 Hz, 3.01 dB at 220 Hz, 0.26 dB at 440 Hz and 0.02 dB at 880 Hz. The level at the cutoff is 0.7071 with the cutoff at 20, 100, 800, 5000, 12000 and 18000 Hz.
- With `highpass 220` together with `cutoff 880` and `resonance 0.5`, the change at each overtone of a saw on A2 is the two changes added, to within 0.01 dB.

Unchanged:

- Tunes without a `highpass` line, and the wave commands: 23 files compared with the build before this entry, byte for byte. They are `scale.txt`, `chords.txt`, `bass.txt` and 20 tunes with a cutoff, with and without resonance, in all four waves.
- The line `render` prints. It does not mention the filters.

Changed:

- `DESIGN.md` has the high-pass: 18 knobs where it had 17, the high-pass before the low-pass in the patch, and its measured check. Its resonance row gives the 24 dB peak in place of "just short of self-ringing".
- The message for the 12 knobs still refused ends `only osc1_wave, highpass, cutoff, resonance, amp_attack and amp_release are`.

Settled:

- The resonance peak is 24 dB with the knob all the way up.

Decided for now:

- The line is called `highpass` and its value is the cutoff, with the range of the low-pass cutoff.
- A tune without the line has no high-pass, as a tune without `cutoff` has no low-pass.
- 12 dB per octave, as flat as it can be over the cutoff, with no resonance: `resonance` belongs to the low-pass and still needs a `cutoff` line.
- The high-pass comes before the low-pass.
- The cutoff is the same for every note, whatever its pitch.

Known limits:

- A high-passed note is quieter and yet taller, as the table shows: the drop of a saw and the edges of a square come through whole, from wherever the wave has fallen back to in between. A saw comes out up to 2.0 times its height and a square up to 2.4 times, measured over every note from `C0` to `B9` with cutoffs from 20 to 18000 Hz. A sine and a triangle stay within 1.12. So a saw above velocity 0.5 can clip on its own with a high-pass, and the clipping warning does not say why.
- It reaches far over its cutoff for a wave with flat parts: a square on A2, 110 Hz, comes out 1.64 times its height with the high-pass down at 20 Hz, because its flat tops sag between the edges.
- A level switched on comes through whole, is under a thousandth after one and a half cycles of the cutoff, and swings 21% past zero on the way.
- Nothing moves the cutoff of the high-pass, and the filter envelope is not planned to.
- Nobody has heard it.

### Resonance

`resonance` works in the tune file, next to `cutoff`. It raises what lies near the cutoff into a peak. The filter envelope is not built yet.

Added:

- `resonance <0 to 1>` in the instrument of a tune file, the range in `DESIGN.md`. A value outside it is refused with its line: `line 6: resonance must be a number from 0 to 1, not "1.5"`.
- The top of the peak is 24 dB times the resonance above the level that came in: 6 dB at 0.25, 12 dB at 0.5, 24 dB at 1. It lies just under the cutoff, and nearer to it the higher the resonance.
- `LowPass` in `src/filter.cpp` takes the resonance beside the cutoff. A resonance of 0 is the filter as it was.
- Resonance checks in `test_filter`, `test_tune` and `test_cli`.

Measured, for sines through a cutoff of 800 Hz, once the filter has settled. The top of the peak is the loudest sine that comes through, found by trying sines closer and closer together. Levels are in dB against the level that went in:

| Resonance | Top of the peak | Where it lies | Level at the cutoff itself | An octave over, 1600 Hz | Rings for |
|---|---|---|---|---|---|
| 0 | no peak | | −3.01 dB | −12.35 dB | 2 cycles, 2.3 ms |
| 0.1 | +2.40 dB | 646 Hz | +1.57 dB | −10.77 dB | 3 cycles |
| 0.2 | +4.80 dB | 724 Hz | +4.39 dB | −10.25 dB | 4 cycles |
| 0.3 | +7.20 dB | 759 Hz | +6.98 dB | −9.97 dB | 5 cycles |
| 0.4 | +9.60 dB | 777 Hz | +9.48 dB | −9.82 dB | 7 cycles |
| 0.5 | +12.00 dB | 787 Hz | +11.93 dB | −9.73 dB | 9 cycles, 11 ms |
| 0.6 | +14.40 dB | 793 Hz | +14.36 dB | −9.68 dB | 11 cycles |
| 0.7 | +16.80 dB | 796 Hz | +16.78 dB | −9.65 dB | 15 cycles |
| 0.8 | +19.20 dB | 798 Hz | +19.19 dB | −9.63 dB | 20 cycles |
| 0.9 | +21.60 dB | 799 Hz | +21.59 dB | −9.62 dB | 26 cycles |
| 1 | +24.00 dB | 799 Hz | +24.00 dB | −9.61 dB | 35 cycles, 43 ms |

- "Rings for" is how long the filter takes to fall to a thousandth, 60 dB down, after a single sample of sound. What rings is the cutoff.
- With the cutoff at 20, 100, 5000 and 18000 Hz the top of the peak and the level at the cutoff are the same, to 0.01 dB.
- At 20 and 100 Hz the ringing lasts as many cycles as at 800 Hz, which at 20 Hz and a resonance of 1 is 1.7 seconds. Near the top of the range it lasts more cycles, 114 at 18000 Hz, which is 6 ms.
- Three octaves under the cutoff a sine is 0.14 dB up at most. Two octaves over it, it is 23.8 dB down at a resonance of 1, against 24.3 dB with none.

Measured, for a tune of one saw on A2, 110 Hz, at velocity 0.5 with `cutoff 880`, against the same tune with no filter. The cutoff sits on the 8th overtone:

| Resonance | 8th overtone, 880 Hz | 7th, 770 Hz | The pitch, 110 Hz | 32nd, 3520 Hz | The note peaks at |
|---|---|---|---|---|---|
| 0 | −3.01 dB | −2.00 dB | 0.00 dB | −24.39 dB | 0.487 |
| 0.25 | +5.70 dB | +5.83 dB | +0.12 dB | −23.91 dB | 0.875 |
| 0.5 | +11.93 dB | +9.82 dB | +0.13 dB | −23.85 dB | 1.111 |
| 0.75 | +17.98 dB | +11.72 dB | +0.14 dB | −23.84 dB | 1.293 |
| 1 | +24.00 dB | +12.35 dB | +0.14 dB | −23.83 dB | 1.574 |

- In WAV files, the same tune at velocity 0.4 with the resonance at 0.5: the 8th overtone is 11.93 dB up, the 7th 9.82 dB and the 9th 8.18 dB.

Changed:

- `resonance` was refused as not built. The message for the 12 knobs still refused now ends `only osc1_wave, cutoff, resonance, amp_attack and amp_release are`.
- `resonance` in a tune with no `cutoff` line is refused, a resonance of 0 included: `line 5: "resonance" needs a "cutoff" line: a tune without one is not filtered`. The two lines may come in either order.
- The clipping warning of `render` ends `lower the velocities of the notes that sound together, or the resonance` when the tune has a resonance above 0.
- `tunes/bass.txt` has `resonance 0.5` after its `cutoff 500`, and velocities of 0.4 where it had 0.6. With 0.6 it reached 1.32 of full scale and was clipped. It now peaks at 0.879, where its notes without the filter peak at 0.4.

Unchanged:

- Tunes without a `resonance` line, and the wave commands: 23 files compared with the build before this entry, byte for byte. They are the three tunes in `tunes/`, with `bass.txt` as it was, and 20 tunes with a cutoff from 20 to 18000 Hz in all four waves.

Settled:

- A tune without a `cutoff` line is not filtered at all. `DESIGN.md` says so.

Decided for now:

- The knob is even in dB: each tenth raises the top of the peak by 2.4 dB.
- The peak is 24 dB at a resonance of 1. The design calls that end "just short of self-ringing"; at 24 dB the filter rings for 35 cycles and is well short of ringing on its own. It is one number in `src/filter.h`.
- A tune with a cutoff and no `resonance` line gets 0, so a tune with only a cutoff sounds as it did. The design's example has 0.3.

Known limits:

- Resonance makes a note taller than its velocity, as the table shows, and nothing turns it down. How much depends on what sits near the cutoff. Worst is a note whose pitch is on the cutoff. The tallest each wave of height 1 came out, over every note from `C0` to `B9` with the cutoff on the note, just beside it, on its 2nd and 3rd overtones, and at 20, 100, 800, 2000, 8000 and 18000 Hz:

  | Resonance | Sine | Square | Saw | Triangle |
  |---|---|---|---|---|
  | 0.25 | 2.0 | 2.5 | 1.8 | 1.6 |
  | 0.5 | 4.0 | 5.0 | 2.6 | 3.2 |
  | 0.75 | 7.9 | 10.1 | 5.1 | 6.4 |
  | 1 | 15.8 | 20.2 | 10.1 | 12.8 |

  So a tune that fitted under full scale can clip once it has resonance, and the warning says by how much. The cure for now is lower velocities or less resonance.
- The level at the cutoff comes up fastest at the bottom of the knob: 4.6 dB over the first tenth, from 3 dB under the level that came in, and close to 2.4 dB a tenth from 0.4 on.
- A long ring is cut short by the release of its note: the filter comes before the amp envelope, so nothing sounds once the release is over.
- A level switched on swings up to 91% past itself at a resonance of 1, where it was 4.3% with none.
- Nobody has heard it.

### Low-pass filter with a cutoff

The start of the filter, built after the end-of-day summary below. A tune file can set `cutoff`, and its notes then go through a low-pass filter. Resonance and the filter envelope are not built yet.

Added:

- `cutoff <Hz>` in the instrument of a tune file, from 20 to 18000 Hz, the range in `DESIGN.md`. A value outside it is refused with its line: `line 5: cutoff must be a number of Hz from 20 to 18000, not "19000"`.
- `src/filter.cpp`: a `LowPass` takes one sample in and gives one out. What lies under the cutoff passes at its level, the cutoff itself is 3 dB down, and each octave over it is 12 dB further down.
- It is a state variable filter in the form that stays stable when the cutoff moves from one sample to the next, the kind `DESIGN.md` asks for. Nothing moves the cutoff yet, so that is not tested.
- In a tune with a cutoff every note has a filter of its own, which starts from silence when the note does. The wave goes through the filter and then through the amp envelope, as in the design. So a filtered note starts and ends where it did before, and is silent when its release is over.
- `tunes/bass.txt`: a bass line of saws with `cutoff 500`.
- `test_filter`, a tenth CTest program, for the filter alone. Cutoff checks in `test_tune` and `test_cli`.

Measured, for sines through a cutoff of 500 Hz, once the filter has settled:

| Sine | Level out, for 1 in | In dB |
|---|---|---|
| 62.5 Hz | 0.9999 | 0.00 |
| 125 Hz | 0.9981 | −0.02 |
| 250 Hz | 0.9702 | −0.26 |
| 500 Hz, the cutoff | 0.7071 | −3.01 |
| 1000 Hz | 0.2421 | −12.32 |
| 2000 Hz | 0.0617 | −24.19 |
| 4000 Hz | 0.0149 | −36.52 |
| 8000 Hz | 0.0032 | −49.86 |

- The level at the cutoff is 0.7071 with the cutoff at 20, 100, 800, 5000, 12000 and 18000 Hz.
- The last octaves fall a little faster than 12 dB: the filter lets nothing through at half the sample rate, 24000 Hz.

Measured, for a tune of one saw on A2, 110 Hz, at velocity 0.5, with `cutoff 880` against the same tune without the line. The cutoff sits on the 8th overtone:

| Overtone | Without | With `cutoff 880` | Change |
|---|---|---|---|
| 1, 110 Hz | 0.3183 | 0.3183 | 0.00 dB |
| 2, 220 Hz | 0.1591 | 0.1588 | −0.02 dB |
| 4, 440 Hz | 0.0796 | 0.0772 | −0.26 dB |
| 8, 880 Hz | 0.0397 | 0.0281 | −3.01 dB |
| 16, 1760 Hz | 0.0198 | 0.0048 | −12.36 dB |
| 32, 3520 Hz | 0.0098 | 0.0006 | −24.39 dB |
| 64, 7040 Hz | 0.0046 | 0.0001 | −37.40 dB |

- The two WAV files of that tune give the same changes to within 0.01 dB, down to the 64th overtone, which is 2 sample values tall in the filtered file.
- The filtered note peaks at 0.4870 and the unfiltered one at 0.4977: the tip of a saw is made of its overtones.
- `tunes/bass.txt` peaks at 0.5643 of full scale, and at 0.5979 with its cutoff line taken out. In its first note, an E2, the 12th overtone at 989 Hz is 12.1 dB further under the pitch than in a plain saw.

Unchanged:

- A tune without a `cutoff` line, and the wave commands: 22 files compared with the last commit, byte for byte, five of each wave and the two older tunes.
- The line `render` prints. It does not mention the cutoff.

Changed:

- `cutoff` was refused as not built. The message for the 13 knobs still refused now ends `only osc1_wave, cutoff, amp_attack and amp_release are`.

Decided for now:

- A tune without a `cutoff` line is not filtered at all. The other knobs that are built default to the value in the design's example, which for the cutoff is 800 Hz; that would have made `tunes/scale.txt` and `tunes/chords.txt` duller, and would have ended the checks that hold a one-note tune against its test tone sample for sample. It is listed in `FEATURES.md` under "To decide".
- With no resonance the filter is as flat as it can be under the cutoff, with no rise near it, and is 3 dB down at the cutoff.
- The cutoff is the same for every note, whatever its pitch. A note far above the cutoff is nearly silent: at `cutoff 20` an A4 comes out 54 dB down.
- `render` takes no option for the cutoff, and the wave commands have no `--cutoff`.

Known limits:

- No cutoff is the same as no filter. At 18000 Hz the overtones of a saw on A4 are 0.02 dB down at 8800 Hz, 0.23 dB at 13200 Hz and 2.43 dB at 17600 Hz, and the filter delays the wave a little, so single samples differ by up to 0.30 from the unfiltered tune at velocity 0.5.
- A filtered wave swings past its height after each sharp edge. Measured over every note from `C0` to `B9` at height 1:

  | Cutoff | Square peaks at | Saw peaks at |
  |---|---|---|
  | 100 Hz | 1.09 | 0.94 |
  | 800 Hz | 1.09 | 1.07 |
  | 2000 Hz | 1.09 | 1.08 |
  | 8000 Hz | 1.12 | 1.12 |
  | 18000 Hz | 1.23 | 1.20 |

  A sine and a triangle stay within 1.04. So a filtered note can peak above its velocity, and can clip where the unfiltered one just fitted; the clipping warning counts it. A saw with the cutoff well under its top overtones peaks lower than unfiltered, as above.
- The filter takes about one cycle of its cutoff to settle after a note starts: a level switched on is within 1% after 1.3 ms at 800 Hz, 10 ms at 100 Hz and 52 ms at 20 Hz. With a low cutoff that is longer than a short attack.
- `info` on a filtered tune still gives one pitch and its level, which says nothing about how dull the sound is. The overtones above were measured in the tests.
- Whether the filter sounds right nobody has heard. The numbers say how much of each frequency comes through.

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
