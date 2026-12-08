# Features

What minisynth is meant to do, ticked when it is built and tested. The reasoning behind each item is in [DESIGN.md](DESIGN.md).

An item marked `[-]` was in the design and is dropped from 1.0, with the reason after it: live playback, and the 12 knobs of the patch that are not built. 1.0 is the renderer and the piano roll as it is. An item marked `[ ]` is still open.

## Sound engine

- [x] Oscillator: sine
- [x] Oscillator: square, band-limited
- [x] Oscillator: saw, band-limited
- [x] Oscillator: triangle, with band-limited corners
- [-] Two oscillators per voice with osc 2 pitch, detune and mix. **Dropped from 1.0:** a note has one oscillator. `osc2_wave`, `osc2_pitch`, `osc2_detune` and `mix` stay refused by the reader
- [x] Envelope: attack, a straight climb from 0 to 1
- [x] Envelope: release, a straight fall to 0 over the release time from whatever level the note has reached
- [-] Envelope: decay and sustain; used for amp and for filter. **Dropped from 1.0:** the envelope is an attack and a release, for the amp only. `amp_decay`, `amp_sustain` and the four `filter_` knobs stay refused
- [x] Low-pass filter, 12 dB per octave, with a cutoff: one for each note, between its wave and its amp envelope
- [x] Low-pass filter: resonance, a peak just under the cutoff whose top is 24 dB times the knob above the level that came in
- [-] Low-pass filter: envelope amount. **Dropped from 1.0:** there is no filter envelope, so the cutoff of a note stays where `cutoff` puts it. `env_amount` stays refused
- [x] High-pass filter, 12 dB per octave, with a cutoff and nothing else: one for each note, before its low-pass
- [x] Delay for the whole tune: everything it plays comes back one delay time later at the feedback times its level, again and again
- [x] Simple reverb for the whole tune, after the delay: a tail that takes the reverb time to fall by 60 dB, made of four delays that feed back and two all-pass delays
- [x] More than one instrument in a tune: each plays its own notes with its own knobs and its own 16 voices, they are added up, and the delay and the reverb take the sum
- [x] Voice that copies what it needs from a note when it starts: a note that sounds in the engine has its own pitch, velocity and end, and plays on after the tune it came from is changed or gone
- [ ] Instrument object owning its patch and 16 voices, with a rule for taking a voice when all are busy; the engine keeps the knobs of each instrument with the notes it is sounding, but takes no voice away: it plays as many notes as it is given, and `can_play` is asked first
- [x] Velocity scales loudness: it is the height of the note's wave
- [ ] Master level with headroom
- [ ] Something that keeps a tune under full scale when its notes come out taller than their velocities: resonance, the high-pass, the echoes of the delay and the reverb all make them so, far beyond the 16 voices the master level was meant to make room for
- [x] An engine that makes a tune one block of samples at a time, once through, each block going on where the last stopped: the same samples, bit for bit, for any block size and on every run; `render` is this engine asked for the whole tune as one block
- [x] The engine plays a tune round and round its loop as well as once through: each pass begins on the sample the one before ends on, and the releases, the echoes and the reverb of a pass ring on over the start of the next; the first pass begins in silence and is the tune once through, sample for sample
- [x] Round and round, a release that rings past the end of the loop is stopped by the first note of its pitch in the next pass, as a repeat stops it within a pass; that is the note itself at the latest, so no note rings on for more than a loop and 5 ms
- [x] Round and round, the notes that ring on from the pass before count against the 16 voices of an instrument: `can_play` is asked which way the tune is played, and refuses a 17th note where the end of the loop runs into its start, with its line. Nothing asks it yet but the tests: `render` plays once through

## Files

- [x] WAV writer, 16-bit mono
- [x] WAV reader for 16-bit mono files, skipping chunks it does not need and refusing anything else with a reason, a folder included
- [x] Tune file reader for the tempo, the bars, `osc1_wave`, `highpass`, `cutoff`, `resonance`, `amp_attack`, `amp_release` and the notes, with errors that name the line
- [x] Tune file reader: a UTF-8 byte-order mark at the very start of the file is skipped, so a tune saved by an editor that adds one is read like any other; Windows line endings are read as well
- [-] Tune file reader: the other 12 knobs; they are refused for now, with the line. **Dropped from 1.0:** the 12 are not built: `osc2_wave`, `osc2_pitch`, `osc2_detune`, `mix`, `env_amount`, `amp_decay`, `amp_sustain`, `filter_attack`, `filter_decay`, `filter_sustain`, `filter_release` and `volume`. The reader goes on refusing each by name, so a tune written for the whole design is not played wrong
- [x] Tune file writer, for what the reader reads: the tempo, the bars, the delay and the reverb if the tune has them, and each instrument with its six knobs and its notes sorted by start, then pitch; `highpass`, `cutoff` and `resonance` only where the instrument has a filter; every number in the fewest digits that read back as the same value; comments, a byte-order mark and Windows line endings are not kept; load-then-save gives the same bytes for a file the program wrote, and the same tune for one that was typed
- [x] `minisynth render <tune.txt> <file.wav>`: a tune played into a WAV file, once through the loop, with no window
- [x] Notes that sound together in a tune are added up: chords, and notes that start while others sound; up to 16 at once in one instrument, counting each until its release is over, and a 17th is refused with its line
- [x] A note that starts in the release of an earlier note of the same pitch in the same instrument stops it: the earlier one falls silent in a straight line over the attack time or 5 ms, whichever is shorter, instead of ringing on under the new one, so a repeated note is no taller than one; its voice is free once it is silent
- [x] `render` warns when notes add up past full scale and the WAV file is clipped
- [ ] A clipping warning that says what made the tune too tall: it says "the notes add up to" also when one note alone is clipped, names the resonance, the delay and the reverb whenever the tune has them, whichever it was, never names the high-pass, and does not say which instrument is the loud one
- [x] `amp_release` in a tune: each note holds to the end of its length and then falls to silence in a straight line over that time, in place of the fixed 5 ms fade
- [x] `cutoff` in a tune, 20 to 18000 Hz: every note goes through the low-pass filter at that cutoff; a tune without the line is not filtered
- [x] `resonance` in a tune, 0 to 1: the filter of every note raises what lies near the cutoff; refused with its line in a tune without a `cutoff` line, which is not filtered
- [x] `render` names the resonance in its clipping warning when the tune has one
- [x] `highpass` in a tune, 20 to 18000 Hz: every note goes through the high-pass filter at that cutoff, with or without a `cutoff` line; a tune without the line has no high-pass
- [x] The WAV file of a tune is the loop, or as much longer as the last release runs past the end of it
- [x] `delay <seconds> <feedback>` in a tune, outside the instrument: a time of 0.001 to 2 seconds and a feedback of 0 to 0.9; a tune without the line has no echoes
- [x] The WAV file of a tune with a delay goes on after the last note until what is left of the echoes is too quiet for a 16-bit file to hold: 16 echoes at a feedback of 0.5, 127 at 0.9
- [x] `render` says when the file runs past the loop for echoes, and names the feedback in its clipping warning when the tune has a delay
- [x] `reverb <seconds>` in a tune, outside the instrument: how long it rings, 0.2 to 10 seconds; a tune without the line has no reverb
- [x] The WAV file of a tune with a reverb goes on for twice the reverb time after the last note or echo, by when the tail is 120 dB down; `render` says so, and names the reverb in its clipping warning
- [x] A note written to last beyond the end of the loop is cut off there and released like any note; one that starts at or after the end is refused with its line
- [x] Any number of `instrument` … `end` blocks in a tune file, one after another, each with its own knobs and notes: a knob may be given once in each and takes its default where it is left out, whatever another block gives it, and `resonance` needs a `cutoff` in its own block
- [x] `render` plays all the instruments of a tune together: a file with one instrument is the same bytes as before, and one with more is each of them alone, added up
- [x] `render` says how many instruments a tune has when it has more than one, counts the notes of all of them, and its clipping warning names the resonance when any of them has one
- [-] Render a tune with the whole instrument: the rest of the patch and the master level. **Dropped from 1.0:** the rest of the patch is the 12 knobs dropped above, and `render` plays the six that are built. The master level is still open, under Sound engine

## Test tone and file summary

Not in the original design. Built first, to have a sound in a file and a way to look at it without speakers.

- [x] `minisynth sine <file.wav> [pitch] [seconds] [loudness] [rate]`: a sine with chosen pitch, length, loudness and sample rate; 440 Hz, 1 second, 0.5 and 48000 unless given
- [x] `minisynth square <file.wav> [pitch] [seconds] [loudness] [rate]`: a square wave with the same values, limits and fades; its loudness is the height of its flat parts
- [x] `minisynth saw <file.wav> [pitch] [seconds] [loudness] [rate]`: a saw, likewise; its loudness is the height its straight line climbs to, and its rounded tips peak a little under that
- [x] `minisynth triangle <file.wav> [pitch] [seconds] [loudness] [rate]`: a triangle, likewise; its loudness is the height its two lines meet at, and its rounded corners peak a little under that
- [x] The pitch is a number of Hz or a note name such as `A4` or `C#3`: capital letter, sharps only, `C0` to `B9`, with `A4` at 440 Hz
- [x] Values out of range are refused with a message and no file is written; the highest pitch follows the sample rate
- [x] 5 ms S-curve fade in and out, so a tone neither starts nor stops with a click
- [x] `--attack <seconds>` on any wave command: the start climbs in a straight line over that time, 0.001 to 5 seconds, in place of the fade in
- [x] `minisynth info <file.wav>`: format, length, peak, and the strongest pitch with its level
- [x] `info` says so when the pitch is unsure: silent file, too few cycles, or only the start of a long file measured

## Help and version

Not in the original design.

- [x] `minisynth --help`, or `-h`: the version, every command with what it takes, every line of a tune file with its range and what a tune has without it, and what the mouse and the keys do in the window; on the standard output, ending with 0
- [x] A command line that is wrong prints the commands alone, on the error output, ending with 2
- [x] The version is 1.0.0, given once, in `CMakeLists.txt`: `minisynth` with no arguments prints it, and so does the first line of `--help`
- [x] `README.md` has every command with its values and ranges, the tune file line for line with an example that plays, and the mouse and keys of the window
- [x] Help checks in `test_cli`: the version in the form of three numbers, every command, every line of the tune file with its range, every mouse and key row, no line over 150 characters; and a tune with every line the help lists, in an order of its own, is played

## Live playback

Dropped from 1.0, all of it.

- [-] SDL audio output calling the same engine as the WAV render; the engine can now be asked for a block at a time and go round the loop, which is what an audio device needs, but nothing opens one yet. **Dropped from 1.0:** the program makes sound into WAV files only, and a tune is heard by rendering it
- [-] New note list swapped in under the SDL audio lock after each edit; the engine cannot be given a changed tune while it plays yet. **Dropped from 1.0:** only live playback needs it. Nothing plays while the window edits, so there is no audio side to hand notes to
- [-] Play, stop and loop; Space is to start and stop, and every instrument is to play though the window shows the first. **Dropped from 1.0:** nothing plays in the window. The engine can still go round the loop, which only the tests use
- [-] An option that saves what live playback made to a WAV file, to be listened to on a machine with speakers. **Dropped from 1.0:** there is no live playback to save, and `render` writes the WAV file

## Window

- [x] `minisynth open <tune.txt>`: a window with the notes of a tune file drawn as a piano roll; nothing can be played
- [x] Piano roll: notes, a row for each semitone, a keyboard down the left side, and lines at bars, beats and sixteenths
- [-] Piano roll: a play line that moves with the sound; it is to follow the count of samples played and not the clock, because an audio device does not keep the time of the clock: SDL's dummy device on this machine asks for 512 samples at a time and makes 2.10 s of sound in 2.00 s. **Dropped from 1.0:** nothing plays in the window, so there is no place in the tune to show
- [x] Add a note with a click of the left button on an empty place of the grid: a sixteenth long, on the sixteenth and in the row the click fell in; `open` prints it as a line of a tune file
- [x] Move a note by dragging it with the left button: into the row under the pointer and by whole sixteenths, as far as the edges of the loop and the rows the window shows; `open` prints the note as it was and as it is when the button is let go
- [x] Stretch a note by dragging its right edge, the last 6 pixels of it, with the left button: longer or shorter by whole sixteenths, no shorter than one and no further than the end of the loop; `open` prints the note as it was and as it is when the button is let go
- [x] Delete a note with a right click on it; `open` prints the note and how many notes are left
- [x] The window redraws once for all the clicks and mouse movements that are waiting, not once for each, so a dragged note keeps up with the pointer: a redraw takes about 5.5 ms under `xvfb-run`, which is longer than a mouse takes to report its next movement
- [ ] The other instruments of a tune in the window: `open` shows the notes of the first one only, and says so; the rest can be neither seen nor edited
- [x] Save from the window: Ctrl+S writes the tune back to the file it was opened from, the notes of the first instrument as they are in the window and everything else as it was read, and `open` prints `saved <tune.txt>: 16 notes in 2 instruments`, or why the file could not be written; what is changed after the last save is lost when the window closes
- [x] A star in the title for changes that are not saved: the title ends in ` *` while the notes in the window are not the ones last saved, or opened with, from the first change and also in the middle of a drag; it goes after a save that worked, or when the notes are put back as they were, and stays after one that failed
- [ ] Load another tune from the window; a tune is opened by naming it to `open` for now
- [ ] Undo: a note that is deleted, moved or stretched cannot be had back, and a drag cannot be abandoned halfway
- [ ] Scroll: only the rows fitted to the tune when it opens can be seen, clicked or dragged to, and a long loop is squeezed into the width, 15 pixels to a bar at 64 bars
- [-] Hear the notes from the window: it makes no sound; this waits for live playback. **Dropped from 1.0:** it waited for live playback, which is dropped. The tune is saved with Ctrl+S and heard with `render`
- [ ] The 18 patch knobs
- [ ] The delay and the reverb in the window: `open` shows the notes of a tune and nothing of its filters, delay or reverb
- [ ] Hand-drawn bitmap font for note names and numbers
- [ ] Change the loop length

## Speed

Not in the original design. Measured on the tune `tools/big_tune.py` writes: 64 bars at 48 beats per minute, 4608 notes, about 15 voices sounding throughout, both filters, a delay and a reverb, 327.8 s of sound.

- [x] Builds are optimised unless another build type is asked for: `CMakeLists.txt` picks `Release` when none is given, where it used to give the compiler no optimisation flag; `render` of the big tune takes 3.8 s where it took 19, and writes the same bytes
- [x] `tools/big_tune.py <tune.txt>`: writes the big tune, the same every time, so a render can be timed again later; it needs Python 3
- [x] A dragged note keeps up with the pointer on a tune of any size: the redraw once for all that is waiting, under Window
- [x] Making a tune a block at a time costs nothing: the samples of the big tune take 3.5 to 3.8 s made with no engine, by the engine as one block, and in blocks of 64, 512 or 4096; round and round in blocks of 512 the engine makes 1920 s of it in 22.5 s, 85 times as fast as it plays

## Testing

- [x] Check macro and test programs run by CTest
- [x] Routine that measures how much of one frequency is in a block of samples
- [x] Routine that finds the strongest frequency in a block of samples, with a hand-written FFT
- [x] Routine that measures how long a sound takes to fall by a number of dB from a given sample on
- [x] Test-tone checks for each wave command: pitch, loudness, length, sample rate, shape between the fades, no click at either end
- [x] Envelope checks: the attack climbs in equal steps, reaches 1 when its time is up and stays there; in a file, the loudness of each wave measured in short stretches follows it; the release falls in equal steps from the level reached, also from partway up the attack, is at 0 when its time is up and stays there; a stop falls in equal steps over its own time from the level reached, held, releasing or climbing
- [x] Note name checks: every name from `C0` to `B9`, what is refused, and the pitch of each note
- [x] Oscillator checks for all four waves: pitch, starting point, shape, overtones, false tones of a high square, saw and triangle against plain ones, pitches at the extremes
- [x] Tune reader checks: what is read from a good file, and each kind of bad line refused with its line number
- [x] Byte-order mark checks: a tune with one at the start, with and without Windows line endings, read as the same tune without, with the same line numbers in errors; in a file, the same WAV bytes; two of them, one after a space, one on a later line and part of one still refused
- [x] Tune render checks: every note at its pitch in its place, silence between notes, velocity, the attack on every note, no click where notes meet or end, the length of the loop at several tempos, and a one-note tune equal to the test tone sample for sample for the length of the note
- [x] Chord checks: every note of a chord at its own level and no other pitch, notes together equal to each alone added up sample for sample, the same sound whatever the order in the file, a chord in a file against its test tones added up, the 16-note limit, the clipping warning
- [x] Repeated note checks: the same note twice in a row is the first alone up to the repeat, the second alone from 5 ms after it and the first falling along a straight line between, for all four waves, in step and out of step, and through the filters; four in a row no taller than one at attacks of 1, 5 and 200 ms; no click where the first stops; which note is stopped, by which repeat and for how long; what is not: another pitch, a note still held, a release as short as the stop; 17 repeats in a row playable; in a file, no clipping warning
- [x] Release checks: every sample of a note against the wave times attack, hold and release worked out by hand, for all four waves; the level along the release read off a square; a release in a file against the test tone turned down along a straight line; the length of the file when the last release runs past the loop; a voice kept until the release is over
- [x] Loop end checks: a note written past the end of the loop equal to one written to end with it, sample for sample; held to the end of the loop and released after it; a cut note in a file against the test tone of the part that fits
- [x] Filter checks, on the filter alone: a sine under the cutoff passes at its level, one at the cutoff is 3 dB down, at 20 Hz, at 18000 Hz and between, and each octave over it is 12 dB further down; the overtones of a saw likewise; silence stays silent; a level switched on is settled on after a swing of 4.3% past it; twice the wave in is twice the wave out; how far a filtered wave swings past its height
- [x] Cutoff checks, in a tune: every sample of a filtered note against the filtered wave times attack, hold and release worked out by hand, for all four waves; silence when the release is over; the overtones of a saw in a tune with a cutoff against the same tune without; filtered notes together equal to each alone added up, and the same note later the same samples later; no click at either end of a filtered square; a tune with the highest cutoff is not the tune without one; in a file, a tune with a cutoff against the same tune without, and `tunes/bass.txt`
- [x] Resonance checks, on the filter alone: the loudest sine that comes through, found by trying them, is 6, 12, 18 and 24 dB up at a resonance of 0.25, 0.5, 0.75 and 1, at cutoffs of 100, 800 and 5000 Hz, and lies just under the cutoff; the level at the cutoff itself, also at 20 and 18000 Hz, and louder with every twentieth of the knob; three octaves under the cutoff and two and three over it nearly as without resonance; the ringing after one sample of sound is at the cutoff, lasts longer the higher the resonance and dies away; a level switched on is still settled on; how tall a wave whose pitch sits on the cutoff comes out
- [x] Resonance checks, in a tune: the overtones of a saw at the cutoff and beside it against the same tune unfiltered, at five settings; every sample of a resonant note worked out by hand, and silence when its release is over; resonance 0 equal to no `resonance` line; notes together equal to each alone added up; in a file, a resonant tune against the same tune unfiltered, the warning when it is clipped, and `tunes/bass.txt`
- [x] High-pass checks, on the filter alone: a sine over the cutoff passes at its level, one at the cutoff is 3 dB down, at 20 Hz, at 18000 Hz and between, and each octave under it is 12 dB further down; the overtones of a saw likewise; silence stays silent; a level switched on comes through whole and falls away to nothing; twice the wave in is twice the wave out; how tall a high-passed saw and square come out
- [x] High-pass checks, in a tune: the note A as a saw in six octaves with the high-pass on the fourth, each against the same tune without it, at its pitch, at its 2nd overtone and in loudness; every sample of a high-passed note worked out by hand, alone and with a low-pass and resonance after it, for all four waves; a high-pass and a low-pass together take off what each does alone; in a file, a high-passed tune against the same tune without, and `tunes/octaves.txt`
- [x] Delay checks, on the delay alone: the delay time as its nearest sample; one sample of sound back at the feedback times its height each delay time, and silence between; no feedback, no echoes; a sound longer than the delay time added to its own echoes sample for sample; a level that never stops built up to 10 times itself at the highest feedback; how many echoes are played, and that those left out add up to under half a step of a 16-bit file
- [x] Delay checks, in a tune: the 16 echoes of a single short note, each on its sample, the note again sample for sample at half the height of the one before, 6.02 dB down each time, with silence between; a tune of chords and filters with a delay against the same tune without, every sample, at four delay times and feedbacks, for all four waves; what is left when the samples end; a feedback of 0 equal to no delay; 16 notes at once still played; in a file, a short note and its echoes against the note alone, the echoes too quiet for the file, the warning when echoes clip a tune, and `tunes/echo.txt`
- [x] Reverb checks, on the reverb alone: silence stays silent; one sample of sound comes out as it went in and its tail begins 1427 samples later; that tail falls by 60 dB in the time asked for and 0.03 seconds, and by 15 dB in each quarter, at six times from 0.2 to 10 seconds; the tail of a tenth of a second of sine within a tenth of the time, where it starts against the sound, and gone by twice the time; twice the sound in is twice out; how tall a held note on the worst pitch comes out
- [x] Reverb checks, in a tune: the tail of a single short note at seven times from 0.2 to 10 seconds, how long it takes to fall by 60 dB and where it is 20 and 40 dB down; the note untouched until its tail begins; a tune of chords, a filter and a delay with a reverb against the same tune through a delay and a reverb by hand, every sample; nothing left at the end; in a file, a short note with and without a reverb, the fall measured in the file, the line `render` prints, the warning when a held note clips, and `tunes/room.txt`
- [x] Instrument checks, in the reader: three blocks read in their order, each with its own knobs, notes and line numbers; a knob left out of one takes its default and not the value of another; the same knob in two blocks is two knobs and twice in one is refused; a resonance refused where its own block has no cutoff, whatever the others have; a block begun before the last has its `end`, one with no `end`, and knobs and notes between blocks, each refused with its line
- [x] Instrument checks, in a tune: two and three instruments together equal to each alone added up, sample for sample, at two tempos; the same within a millionth whatever their order; an instrument without notes adds nothing; a sine in one instrument untouched by the low-pass of another, 2.5 octaves under it; each with its own release, and the tune as long as the one that rings longest; a note repeated by another instrument not stopped, where the same two notes in one instrument are; 16 notes at once in each of three instruments playable and a 17th in the second refused with its line; a delay and a reverb over three instruments against the same tune through a delay and a reverb by hand, every sample; a file of two instruments equal to the tune built by hand
- [x] Instrument checks, in a file: a tune of two instruments against the files of each alone added up, to within one step of a 16-bit file; the pitch of each at the level of its own wave; the line `render` prints; the order of the two not heard; the warning when two instruments clip a tune that neither clips alone, and the resonance of either named in it; `open` given both and saying it shows the first; and `tunes/duet.txt`
- [x] Robustness checks for what is built: the shortest notes, the lowest and highest pitches and the extremes of `delay`, `reverb`, `highpass`, `cutoff`, `resonance`, `amp_attack` and `amp_release`, for all four waves, give no invalid numbers
- [x] Same tune, same samples on every run
- [x] Piano roll checks, on the picture in memory with no window: every note in its place pixel for pixel and nothing else in a note's colour, a note past the end of the loop drawn as one that ends with it, the shortest note in the longest loop, the lines at bars, beats and sixteenths, the rows and keyboard against the piano, every note from `C0` to `B9` on one picture
- [x] Window checks with SDL's dummy video driver: it opens, closes on its close button and on Escape and on no other key, says why when no window can be opened, and refuses to open one nobody can see
- [x] Click checks, on the list of notes with no window: the note a click adds from any pixel of its sixteenth and row, the picture changed in that box and nowhere else, the notes kept in order, the corners of the grid, the longest loop, and nothing added by a click on a note, on the keyboard or outside the rows; with the dummy video driver, mouse events reach the window's own notes, and only those of the left button
- [x] Drag checks, on the list of notes with no window: a note picked up by any pixel of it and by no other, the one on top where two overlap; the note under the pointer all along a drag and a whole number of sixteenths from where it began; the picture changed in the old box and the new one and nowhere else; the stops at the four edges, for a note off the grid and for one that runs past the end of the loop; the list kept in order and the other notes untouched; with the dummy video driver, a drag through mouse events, one let go outside the window, one with no movement, and none for another button
- [x] Stretch checks, on the list of notes with no window: which columns of a note pick it up by its end, for wide and narrow notes; the length a whole number of sixteenths all along a pull, with the pointer in the last of them; the picture changed at the end of the note and nowhere else; the shortest and longest for notes on and off the grid, in a crowded loop, and for one that runs past the end of the loop; the start, row and other notes untouched; with the dummy video driver, a pull through mouse events, one let go outside the window, one with no movement, and none for another button
- [x] Delete checks, on the list of notes with no window: a note deleted from any pixel of it and the rest of the list untouched, the picture then that of the notes left, nothing deleted from beside a note, the keyboard or outside the rows, the one on top where two overlap, one of two that are the same, the list down to empty; with the dummy video driver, right clicks through mouse events, the number of notes left, none for the middle button, and none while a note is being dragged
- [x] Redraw checks with SDL's dummy video driver: 480 movements of a dragged note that are waiting when the window opens are one redraw and leave the note where the last one put it, a click that comes after a redraw gets a redraw of its own, and movements that change nothing get none
- [ ] A check run by CTest that the window shows the picture: compared by hand for now, a screenshot under `xvfb-run` against the picture in memory
- [-] Measured checks for the knobs that are not built: osc 2 pitch and detune, decay and sustain, the envelope amount of the filter, the low-pass staying stable while its cutoff moves fast, robustness with those knobs at their extremes. **Dropped from 1.0:** the knobs they would measure are dropped, and with no filter envelope the cutoff of a note does not move
- [ ] Measured checks still to build: clicks when a voice is taken, the 17th note taking the voice the rule says, headroom
- [x] Engine checks, once through: 27 tunes, the seven in `tunes/` and others with every wave, both filters, repeats, a delay and a reverb, each against the same tune worked out with no engine, every note in turn from its first sample to its last, bit for bit: in one block, from `render_tune`, in blocks of 1, 2, 37, 64, 512, 4096 and 48000 samples and in blocks of a different size every time; blocks that end on the first sample of a note, of its release and of its stop and on its last, and one sample to either side; a call writes its block and nothing else, and a call for no samples nothing; the engine keeps nothing of the tune it was made from; after the tune it goes on, in silence or with what is left of the echoes and the reverb, under half a step of a 16-bit file
- [x] Engine checks, round and round: the same 27 tunes for three passes and a bit, each against its loop written out as one long tune and worked out with no engine, bit for bit: in one block, in blocks of 1, 37, 64, 512, 4096 and 48000 samples, in blocks of a different size every time, and in blocks that end on the last sample of a pass, the first of the next and the one after; the first pass against the tune once through
- [x] Loop point checks: a release that rings over the start of the next pass sample for sample as it rings after the loop once through, and the third pass equal to the second; the second echo of a note a second into the next pass at a quarter of the note, where the first pass is silent; the tail of a reverb over the start of the next pass as after the loop once through; a release stopped by a repeat in the next pass, by itself a loop later, and what is not stopped: another pitch, a release already over, one as short as the stop; a repeat in the same pass comes first; the position counted on through five passes; a tune with nothing to play
- [x] Voice checks, round and round: 16 notes on the first beat and one that rings over the loop point refused, with its line and "when the loop comes round"; playable with a release that is over in time, to the tick, or with 15; a note that is being stopped still has its voice; another instrument has its own; a tune refused once through refused in the same words
- [-] Live output equals offline render under `SDL_AUDIODRIVER=dummy`, also while songs are swapped in: every sample the audio callback hands over kept and compared with the engine's own, over several passes of the loop, and with notes added, moved and deleted while it plays. **Dropped from 1.0:** there is no live output to compare
- [-] Play line checks: in the picture in memory, the line in the column of its sample position and nothing else changed; while playing under the dummy audio and video drivers, the position and the column at every redraw, the column right each time, moving forward and jumping back only at the loop point; two screenshots under `xvfb-run` a moment apart. **Dropped from 1.0:** there is no play line
- [x] WAV round trip
- [x] Tune file round trip: a tune with everything a file can hold written out line for line, read back as the same tune and written again as the same bytes; numbers that take 17 digits read back to the last bit; no `delay`, `reverb`, `highpass`, `cutoff` or `resonance` line for a tune without; notes written in order whatever order they are in
- [x] Save checks: with the dummy video driver, Ctrl+S hands over the tune with what the mouse has done so far, a dragged note where it is, the second instrument, the delay and the reverb untouched, and S alone, Shift+S, Ctrl with another key and a key held down save nothing; in a file, `open` writes the tune back and prints the line, the seven tunes in `tunes/` saved as they are render to the same WAV bytes as before and are the same bytes saved again, an edit is there when the file is opened again, and a file that cannot be written is said so
- [x] Star checks with the dummy video driver, on the title the window has at each redraw: none as it opens, one after a note is added, still there after a save that failed, gone after one that worked, back after a note is deleted, gone when the same note is added again, there in the middle of a drag, gone when the note is dragged back, and still there after Ctrl+S with nobody to save the tune

## To decide before building the part it affects

- [ ] Window layout; for now the window is 1024 by 640 pixels, cannot be resized, and is all piano roll: a keyboard 56 pixels wide, then the whole loop across the rest
- [ ] Which notes the roll shows before there is scrolling; for now the rows are fitted to the notes of the tune, at most 20 pixels tall, so the keyboard is a different part of the piano from tune to tune
- [ ] Whether the roll shows velocity and lets it be changed; for now every note is the same colour, a note added in the window gets 0.8 and nothing there changes it
- [ ] How octaves are named on the keyboard once there are letters; a red dot marks middle C for now
- [ ] Whether `open` refuses a tune `render` cannot play; it shows it for now
- [ ] The length and velocity of a note added with a click; a sixteenth and 0.8 for now, 0.8 being the velocity in the design's example. In an instrument with resonance that is loud: one note added to the bass of `tunes/duet.txt` and saved took its render from a peak of 0.79 of full scale to 1.93, clipped
- [ ] The grid, and whether it can be changed; sixteenths for now, also in a long loop where the sixteenth lines are too close to be drawn
- [ ] What a click on a note does; it picks the note up, and with no movement puts it down unchanged, so no note is added on top of another; one added just before a note of the same pitch can still overlap it
- [ ] Whether a dragged note is snapped to the grid; for now it moves by whole sixteenths, so a note that began off the grid stays as far off it, and a stretched note likewise keeps what its length had over a whole number of sixteenths
- [ ] How much of a note is its edge, and how the window shows it; the last 6 pixels for now, or the right half of a note under 12 wide, with nothing to show it
- [ ] Whether the window shows which note is picked up; nothing marks it for now, other than that it moves
- [ ] The shortest a note can be stretched to; a sixteenth for now
- [ ] Whether the left edge of a note can be dragged too; not for now
- [ ] Whether a deleted note can be had back; not for now, there is no undo, and the right click is not asked about
- [ ] What a right click does while a note is being dragged; nothing for now
- [ ] Whether a note can be deleted from the keyboard as well; only the right mouse button deletes for now
- [ ] What the window does when an edit makes a 17th note sound at once; nothing for now, so such a note can be added and `render` would then refuse the tune
- [ ] Whether closing the window asks first when there are changes that are not saved; it closes at once for now, and what was changed since the last Ctrl+S is lost
- [x] How the window shows that there are changes not saved: a ` *` at the end of its title, which a save that worked takes away
- [ ] Whether the window says more when a save fails; the star that stays is the only sign in the window for now, and there is none when there was nothing to save; `open` prints the reason
- [ ] Whether a save goes through a second file that then takes the place of the first; for now the tune file is written over in place, so a disk that fills up halfway leaves it cut short
- [ ] Whether a save may drop the comments of a file that was typed; it does for now, as the design has it, without asking, and all seven tunes in `tunes/` have comments
- [ ] Whether `open` goes on printing each change now that the window can save; it does for now, and `open` cannot list the notes in the window
- [ ] What stretching does to a note written to last beyond the end of the loop; for now it is stretched from the length it has in the loop, so it loses what was written past the end
- [ ] Whether a note can be dragged to hang over the end of the loop; for now it stops where its end reaches the end of the loop, and a note already past it does not move right
- [ ] What becomes of a note put down on another of the same pitch; both are kept for now, one drawn over the other
- [ ] Whether the press that adds a note can go on to drag it; not for now
- [x] A tune may have any number of instruments; nothing limits them but the time a render takes
- [x] Each instrument has 16 voices of its own, as the design has it, so a tune of two can sound 32 notes at once
- [x] A note is stopped by a repeat of its pitch in its own instrument only: the same pitch in another instrument is another sound
- [x] The format line stays `minisynth 1`: every tune written before reads as it did. A build from before this refuses a tune with a second instrument, with `there is already an instrument on line …; a tune has only one`
- [ ] How the window shows a tune with more than one instrument, and how one is chosen to edit; `open` shows the first for now
- [ ] Whether instruments get names; they are told apart by their order in the file for now, and an error names the line and not the instrument
- [ ] How instruments are balanced against each other; by the velocities of their notes for now, since `volume` is not built
- [ ] Whether an instrument without notes is kept; it is read and adds nothing for now
- [x] The notes that ring over the loop point count against the 16 voices of the next pass
- [x] A release that rings over the loop point is stopped by a repeat of its pitch in the next pass, like any repeat: otherwise a tune whose last note is its first would be twice as tall where it comes round, and a release longer than the loop would pile up on itself
- [-] Whether the first pass of loop playback should sound like the later ones; it begins in silence for now, and every pass after it begins with the end of the one before still ringing. **Dropped from 1.0:** nothing but the tests plays a tune round and round, and `render` plays it once through
- [-] What the window does with a tune that can be played once through but not round and round; nothing is built that plays round and round yet. **Dropped from 1.0:** the window plays nothing, so it makes no difference to it
- [ ] Whether `render` can play a tune more than once round, so that the loop point can be looked at in a file; it plays once through for now
- [x] How live playback is shown to work on a machine with no sound card: from the samples the dummy audio device is handed and from the pixels of the play line, as listed under Testing. What that cannot show is how it sounds, and whether the line is in step with what is heard
- [-] How far the play line runs ahead of what is heard on a real sound card, which plays a block some time after it is made; it cannot be measured here. **Dropped from 1.0:** there is no play line and nothing is played on a sound card
- [ ] Whether the engine itself keeps to 16 voices; it plays whatever it is given for now
- [ ] Rule for which voice a new note takes; a tune with a 17th note sounding at once, counting those still in their release, is refused for now
- [ ] How far the master level turns the instrument down; until it is built a render adds notes up as they are, so a loud chord is clipped, with a warning
- [ ] Knob defaults and the range of the envelope amount; a tune file without them gets `osc1_wave saw`, `amp_attack 0.005` and `amp_release 0.3` for now, the values in the design's example
- [x] A tune without a `cutoff` line is not filtered at all, so the tunes written before the filter sound as they did; no value of the knob gives the same, since at 18000 Hz the filter still turns the top overtones down a little
- [x] What the tune file writer writes for a tune without a `cutoff`, `highpass`, `delay` or `reverb` line: nothing, since each of those lines would change the sound of a tune that has none; the design had it always write all 18 knobs
- [ ] What a tune with a cutoff and no `resonance` line gets; 0 for now, so a tune with only a cutoff sounds as it did, where the design's example has 0.3
- [ ] What the filter is with a resonance of 0; for now it is as flat as it can be under the cutoff and 3 dB down at it
- [x] How far the resonance goes: the top of the peak is 24 dB times the knob above the level that came in, so 24 dB at 1, where the filter rings for 35 cycles of the cutoff after a sharp edge
- [ ] Whether the high-pass stays as plain as it is; for now it is 12 dB per octave like the low-pass, 3 dB down at its cutoff, with no resonance, and the filter envelope will not move it
- [x] The high-pass line is called `highpass`, where the low-pass has `cutoff`
- [ ] What keeps a tune under full scale. Nothing does for now: `render` writes the file clipped and warns. The filters, the delay and the reverb all make a tune taller than its velocities, and they multiply:
  - Resonance: a saw at velocity 0.5 with the cutoff on its 8th overtone peaks at 0.49 with none, 1.11 at a resonance of 0.5 and 1.57 at 1. A note whose pitch sits on the cutoff is worst: at a resonance of 1 a sine is 15.8 times its height, a square 20.2, a saw 10.1 and a triangle 12.8.
  - The low-pass with no resonance: a square swings 9% past its height after each edge with the cutoff at 2000 Hz or under, and up to 23% at 18000 Hz.
  - The high-pass: a saw is up to 2.0 times its height and a square up to 2.4 times, though both are quieter.
  - The delay: echoes add to the notes they land on. `tunes/scale.txt` peaks at 0.90 and reaches 1.34 with `delay 0.25 0.5`; a sound that never stops is built up to 10 times its level at a feedback of 0.9.
  - More instruments: each adds its notes to the rest. `tunes/duet.txt` peaks at 0.79, where its bass alone peaks at 0.57 and its lead alone at 0.38.
  - Going round: what rings on from the end of a pass adds to the start of the next. `tunes/scale.txt` begins its second pass with 0.62 of full scale already sounding, and `tunes/duet.txt` peaks at 0.7958 from its second pass on, where its first peaks at 0.7934. Of the seven tunes in `tunes/` only the duet peaks higher for going round.
  - The reverb: held notes build it up. `tunes/scale.txt` reaches 0.96 with `reverb 2` and 1.06 with `reverb 10`; a square held on the worst pitch is 8.7 times its height at 10 seconds.
  - What could be done: a master level that turns everything down by a fixed amount, which would have to be 20 times to cover resonance alone; a limiter or a soft bend at the output, which changes the sound of loud tunes; a filter that turns its own sound down as its resonance goes up, and a delay and reverb that do the same; or leaving it to the tune, as now, with lower velocities. `tunes/bass.txt` and `tunes/octaves.txt` have velocities of 0.4 for this reason.
- [ ] Whether the cutoffs follow the pitch of a note; they are the same for every note for now, so a note far over the low-pass cutoff is nearly silent and one far under the high-pass cutoff is thin
- [ ] Whether the wave commands get a `--cutoff` beside `--attack`; not for now, the filter is heard through a tune only
- [ ] The range of the tempo and of the bars; 20 to 400 beats per minute, fractions allowed, and 1 to 64 bars for now
- [x] How a note in a tune ends: with its release, over `amp_release`; the fixed 5 ms fade is gone from tunes
- [ ] Shape of decay and release: straight lines like the attack, or curves; the release is a straight line for now
- [ ] Whether a note released partway up its attack takes the whole release time or keeps the slope of a release from the top; the whole time for now
- [ ] Whether the test tone keeps its fixed 5 ms fades now that the envelope has a release; it keeps them for now
- [ ] How the waves are levelled against each other in the mix: each has the same height now, so a square sounds louder than a sine and a saw or triangle peaks a little under its height
- [-] What an oscillator does when osc 2's pitch offset takes a high note to half the sample rate or past it; the oscillator needs its pitch below that. **Dropped from 1.0:** there is no osc 2
- [ ] The range of notes the piano roll and the tune file allow; the note-name reader takes `C0` to `B9`
- [x] WAV sample format: 16-bit mono for now
- [x] A render lets the last release tail ring out, so the file can be longer than the loop; asked about again in the bug round, when a 4 bar tune at 125 beats per minute came out 7.98 s long for a loop of 7.68 s, and kept
- [ ] Whether anything but the line `render` prints tells the loop apart from what rings out after it; `info` knows only the file, so its length reads as if the tune ran long
- [ ] Whether `minisynth` says which build it is; it prints its version, with no arguments and at the top of `--help`, which tells one release from another but not one build from the next. A report of echoes stopping dead in a render turned out to come from an old build
- [x] A tick goes to its nearest sample
- [x] A note written past the end of the loop is cut off there; one that starts at or after the end is refused
- [ ] Whether the same note written twice is two notes; it is for now, and twice as loud
- [x] A note that is still held when the same pitch starts again is not stopped: notes written to overlap on purpose stay as written. Both sound, and when the earlier one ends its release rings under the later one. Only a note already in its release is stopped
- [ ] How fast a stopped note falls silent; over the attack time or 5 ms, whichever is shorter, for now, so with a slow attack there is a dip between the two
- [ ] Whether a stopped note should hand its voice to the note that stops it; it keeps it for the 5 ms it takes to fall silent for now, so with all 16 voices sounding a repeat is refused as the 17th
- [ ] What the reader does with a file that is not UTF-8 or plain text, such as UTF-16, which Windows editors call "Unicode"; it is refused for now with `line 1: a tune file begins with the line "minisynth 1"`, which does not say what is wrong, and so is a file with old Mac line endings
- [ ] What the reader does with a note length too large to be a number of ticks; it is read as a billion ticks for now, and a save writes it back as `1000000000`, not as it was typed
- [x] In loop playback a release that runs past the end of the loop rings on over the start of the next pass, and so do the echoes of a delay and the tail of a reverb; in a render they follow the loop. Loop playback is not built yet
- [x] The time of the delay is in seconds, like the envelope times, so it does not follow the tempo: an eighth at 120 beats per minute is written 0.25
- [ ] Whether the reverb gets a level of its own; for now it is added at a quarter of what its delays give, so the tail of a short note starts out 10 to 21 dB under the note, nearer the longer the time, and a long time is also a loud reverb for notes that are held
- [x] The reverb time is 0.2 to 10 seconds. Under 0.2 the tail cannot be made as short as asked: the all-pass delays alone ring for 0.1 seconds
- [ ] Whether the reverb stays this simple; with four delays the tail of a short note flutters and has a tone of its own, it is as bright at its end as at its start, and a note held on a pitch one of the delays rings at is built up to as much as 8.7 times its height at 10 seconds
- [ ] How long the tail is played in a render; twice the reverb time for now, by when it is 120 dB down
- [ ] Whether the delay comes before the reverb; it does for now, so echoes ring, and the reverb is not echoed
- [ ] The ranges of the delay; a time of 0.001 to 2 seconds and a feedback of 0 to 0.9 for now, which at their highest give 254 seconds of echoes after the last note
- [ ] Whether the delay gets a level of its own; for now the first echo is at the feedback times the level of the sound, so quiet echoes are also few and many echoes are also loud
- [ ] How long the echoes are played in a render; for now until those left, added up, are under half a step of a 16-bit file for a sound at full scale. Tunes up to 4.6 times full scale still end at 0; one made 3179 times full scale on purpose, 16 squares at full resonance with the delay tuned to them, ends at 325 of 32767
- [ ] Where the delay and the reverb sit against the master level; there is none yet, so nothing comes after them
- [ ] Command-line options for rendering a tune; the wave commands take plain values in a fixed order, and `--attack`, and `render` takes the tune file and the WAV file and no options, for now
- [ ] Number of undo steps
- [x] What 1.0 is: the renderer and the piano roll as it is. Live playback and the 12 knobs that are not built are dropped, and marked `[-]` above
- [x] What a save writes: the whole tune, not only the instrument the window shows
- [x] What the star in the title goes by: the notes against the ones last saved, not a count of changes, so notes put back as they were take it away
- [x] Where the version is written: once, in `CMakeLists.txt`, and the program prints it from there
- [x] What a wrong command line prints: the commands alone. The tune file and the window are in `--help`
- [ ] What becomes of `DESIGN.md` now that 1.0 is smaller than it. It still describes live playback and all 18 knobs, says "Almost nothing here is built yet", and lists as not decided things that are. Its example tune is refused at line 9, for `osc2_wave`, and with only the six knobs that are built it clips, at 1.91 of full scale. `README.md` describes what is built
- [ ] What the reader says of a knob that is dropped; it still says `the knob "osc2_wave" is not built yet`, which promises what 1.0 does not have
- [ ] Whether `render` ends with 0 when the file is clipped; it does for now, after the warning. One square note with its pitch on the cutoff, at a resonance of 1 and a velocity of 0.8, renders at 16.1 times full scale with 57797 samples clipped, and ends with 0
- [ ] Whether `open` ends with 1 when a save failed; it ends with 0 for now, having printed why
- [ ] What Ctrl+S does while a note is being dragged; it saves the note where it is at that moment for now
- [ ] Where the star goes in the title; at the end for now, where a long path can push it out of sight in a narrow title bar
- [ ] Whether there is a `--version`; not for now: the version is in the first line of what `minisynth` and `minisynth --help` print

## Later, not planned now

- A window that can be resized, and zooming in on a long loop
- Faster engine tests: `test_engine` holds 27 tunes against the tune worked out plainly at every block size it tries, once through and round and round, and takes 7 of the 13 seconds of `ctest`, and 37 of 67 in a build with `-DCMAKE_BUILD_TYPE=Debug`
- An LFO for vibrato or filter movement
- Stronger band-limiting, if the false tones left near the top of the range can be heard
- Named options for the plain values of the wave commands, so a length can be given without a pitch
- `info` for stereo files and other sample formats
- `info` showing how the loudness changes over the file, to see an attack without measuring it by hand
- `info` measuring the pitch of a whole long file, not only its first 21.85 s
- `info` naming more than one pitch, or the pitch from moment to moment: for a tune or a chord it now names only the loudest
- A render that brings the last release round to the start of the loop, for a file that repeats without a gap; the engine can play round and round now, so this is its second pass written to a file
- Writing long files piece by piece: 600 s at 192000 samples per second now takes 680 MB of memory, and a tune with `delay 2 0.9` runs on for 254 s after its last note
- `info` showing how bright a file is and how long it takes to die away: the overtones, echoes and tails of the filters, the delay and the reverb were all measured in the tests
- A reverb that sounds less simple: more delays, and a tail that loses its high part first
- Link-time optimisation (`-flto`): in a trial build it took making the samples of the big tune from 3.47 s to 2.08 s with the same bytes in the WAV file, because each part's `next()` is in a file of its own and cannot otherwise be built into the note loop; left off for now
- A faster note loop: of the 3.5 s the optimised build spends making the samples of the big tune, the oscillators take 1.3 s, the two filters 1.2 s and the envelope 0.5 to 0.75 s, all once for each note that sounds; the reverb takes 0.18 s, the delay 0.05 s and writing the file 0.11 s
- Redrawing less of the window: every redraw draws the whole roll again, 0.85 ms for the big tune, and copies the whole picture into the window, 4.7 ms under `xvfb-run`; how long the copy takes on a real screen is not measured
- The line `XIO: fatal IO error` that the screenshot command in `README.md` ends with when it kills the window; it was there before the window was changed and has not been looked into
- A check run by CTest that the example tune in `README.md` plays and that its example commands run; they were run by hand when it was written
- The `BadWindow` error that `xdotool key --window … Escape` ends with: the window closes when the key goes down, and the key going up is then sent to a window that is gone. `xdotool keydown --window … Escape` closes the window with no error
