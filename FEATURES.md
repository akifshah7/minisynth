# Features

What minisynth is meant to do, ticked when it is built and tested. The reasoning behind each item is in [DESIGN.md](DESIGN.md).

## Sound engine

- [x] Oscillator: sine
- [x] Oscillator: square, band-limited
- [x] Oscillator: saw, band-limited
- [x] Oscillator: triangle, with band-limited corners
- [ ] Two oscillators per voice with osc 2 pitch, detune and mix
- [x] Envelope: attack, a straight climb from 0 to 1
- [x] Envelope: release, a straight fall to 0 over the release time from whatever level the note has reached
- [ ] Envelope: decay and sustain; used for amp and for filter
- [ ] Low-pass filter, 12 dB per octave, with cutoff, resonance and envelope amount
- [ ] Voice that copies what it needs from a note when it starts
- [ ] Instrument object owning its patch and 16 voices, with a rule for taking a voice when all are busy
- [x] Velocity scales loudness: it is the height of the note's wave
- [ ] Master level with headroom
- [ ] Loop playback of a fixed number of bars, with release tails ringing past the loop point
- [ ] Same samples for any buffer size and on every run

## Files

- [x] WAV writer, 16-bit mono
- [x] WAV reader for 16-bit mono files, skipping chunks it does not need and refusing anything else with a reason, a folder included
- [x] Tune file reader for the tempo, the bars, `osc1_wave`, `amp_attack`, `amp_release` and the notes, with errors that name the line
- [ ] Tune file reader: the other 14 knobs; they are refused for now, with the line
- [ ] Tune file writer; load-then-save gives the same bytes
- [x] `minisynth render <tune.txt> <file.wav>`: a tune played into a WAV file, once through the loop, with no window
- [x] Notes that sound together in a tune are added up: chords, and notes that start while others sound; up to 16 at once, counting each until its release is over, and a 17th is refused with its line
- [x] `render` warns when notes add up past full scale and the WAV file is clipped
- [x] `amp_release` in a tune: each note holds to the end of its length and then falls to silence in a straight line over that time, in place of the fixed 5 ms fade
- [x] The WAV file of a tune is the loop, or as much longer as the last release runs past the end of it
- [x] A note written to last beyond the end of the loop is cut off there and released like any note; one that starts at or after the end is refused with its line
- [ ] Render a tune with the whole instrument: the rest of the patch and the master level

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

## Live playback

- [ ] SDL audio output calling the same engine as the WAV render
- [ ] New note list swapped in under the SDL audio lock after each edit
- [ ] Play, stop and loop

## Window

- [ ] Piano roll: draw notes, grid and playhead
- [ ] Add, move, resize and delete notes with the mouse, snapped to the grid
- [ ] Scroll
- [ ] The 17 patch knobs
- [ ] Hand-drawn bitmap font for note names and numbers
- [ ] Change the loop length
- [ ] Undo
- [ ] Save and load from the window

## Testing

- [x] Check macro and test programs run by CTest
- [x] Routine that measures how much of one frequency is in a block of samples
- [x] Routine that finds the strongest frequency in a block of samples, with a hand-written FFT
- [x] Test-tone checks for each wave command: pitch, loudness, length, sample rate, shape between the fades, no click at either end
- [x] Envelope checks: the attack climbs in equal steps, reaches 1 when its time is up and stays there; in a file, the loudness of each wave measured in short stretches follows it; the release falls in equal steps from the level reached, also from partway up the attack, is at 0 when its time is up and stays there
- [x] Note name checks: every name from `C0` to `B9`, what is refused, and the pitch of each note
- [x] Oscillator checks for all four waves: pitch, starting point, shape, overtones, false tones of a high square, saw and triangle against plain ones, pitches at the extremes
- [x] Tune reader checks: what is read from a good file, and each kind of bad line refused with its line number
- [x] Tune render checks: every note at its pitch in its place, silence between notes, velocity, the attack on every note, no click where notes meet or end, the length of the loop at several tempos, and a one-note tune equal to the test tone sample for sample for the length of the note
- [x] Chord checks: every note of a chord at its own level and no other pitch, notes together equal to each alone added up sample for sample, the same sound whatever the order in the file, a chord in a file against its test tones added up, the 16-note limit, the clipping warning
- [x] Release checks: every sample of a note against the wave times attack, hold and release worked out by hand, for all four waves; the level along the release read off a square; a release in a file against the test tone turned down along a straight line; the length of the file when the last release runs past the loop; a voice kept until the release is over
- [x] Loop end checks: a note written past the end of the loop equal to one written to end with it, sample for sample; held to the end of the loop and released after it; a cut note in a file against the test tone of the part that fits
- [x] Robustness checks for what is built: the shortest notes, the lowest and highest pitches and the extremes of `amp_attack` and `amp_release`, for all four waves, give no invalid numbers
- [x] Same tune, same samples on every run
- [ ] Measured checks still to build: osc 2 pitch and detune, decay and sustain, filter, clicks when a voice is taken, the 17th note taking the voice the rule says, headroom, robustness with the knobs still to come at their extremes
- [ ] Buffer-size independence
- [ ] Live output equals offline render under `SDL_AUDIODRIVER=dummy`, also while songs are swapped in
- [x] WAV round trip
- [ ] Tune file round trip

## To decide before building the part it affects

- [ ] Window layout
- [ ] Rule for which voice a new note takes; a tune with a 17th note sounding at once, counting those still in their release, is refused for now
- [ ] How far the master level turns the instrument down; until it is built a render adds notes up as they are, so a loud chord is clipped, with a warning
- [ ] Knob defaults and the range of the envelope amount; a tune file without them gets `osc1_wave saw`, `amp_attack 0.005` and `amp_release 0.3` for now, the values in the design's example
- [ ] The range of the tempo and of the bars; 20 to 400 beats per minute, fractions allowed, and 1 to 64 bars for now
- [x] How a note in a tune ends: with its release, over `amp_release`; the fixed 5 ms fade is gone from tunes
- [ ] Shape of decay and release: straight lines like the attack, or curves; the release is a straight line for now
- [ ] Whether a note released partway up its attack takes the whole release time or keeps the slope of a release from the top; the whole time for now
- [ ] Whether the test tone keeps its fixed 5 ms fades now that the envelope has a release; it keeps them for now
- [ ] How the waves are levelled against each other in the mix: each has the same height now, so a square sounds louder than a sine and a saw or triangle peaks a little under its height
- [ ] What an oscillator does when osc 2's pitch offset takes a high note to half the sample rate or past it; the oscillator needs its pitch below that
- [ ] The range of notes the piano roll and the tune file allow; the note-name reader takes `C0` to `B9`
- [x] WAV sample format: 16-bit mono for now
- [x] A render lets the last release tail ring out, so the file can be longer than the loop
- [x] A tick goes to its nearest sample
- [x] A note written past the end of the loop is cut off there; one that starts at or after the end is refused
- [ ] Whether the same note written twice is two notes; it is for now, and twice as loud
- [ ] What the reader does with a note length too large to be a number of ticks; it is read as a billion ticks for now, which a save would not write back as it was
- [ ] What becomes of a release that runs past the end of the loop in loop playback; in a render it follows the loop
- [ ] Command-line options for rendering a tune; the wave commands take plain values in a fixed order, and `--attack`, and `render` takes the tune file and the WAV file and no options, for now
- [ ] Number of undo steps

## Later, not planned now

- More than one instrument
- An LFO for vibrato or filter movement
- Stronger band-limiting, if the false tones left near the top of the range can be heard
- Named options for the plain values of the wave commands, so a length can be given without a pitch
- `info` for stereo files and other sample formats
- `info` showing how the loudness changes over the file, to see an attack without measuring it by hand
- `info` measuring the pitch of a whole long file, not only its first 21.85 s
- `info` naming more than one pitch, or the pitch from moment to moment: for a tune or a chord it now names only the loudest
- A render that brings the last release round to the start of the loop, for a file that repeats without a gap
- Writing long files piece by piece: 600 s at 192000 samples per second now takes 680 MB of memory
