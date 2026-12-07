# Features

What minisynth is meant to do, ticked when it is built and tested. The reasoning behind each item is in [DESIGN.md](DESIGN.md).

## Sound engine

- [x] Oscillator: sine
- [x] Oscillator: square, band-limited
- [x] Oscillator: saw, band-limited
- [x] Oscillator: triangle, with band-limited corners
- [ ] Two oscillators per voice with osc 2 pitch, detune and mix
- [x] Envelope: attack, a straight climb from 0 to 1
- [ ] Envelope: decay, sustain and release; used for amp and for filter
- [ ] Low-pass filter, 12 dB per octave, with cutoff, resonance and envelope amount
- [ ] Voice that copies what it needs from a note when it starts
- [ ] Instrument object owning its patch and 16 voices, with a rule for taking a voice when all are busy
- [ ] Velocity scales loudness
- [ ] Master level with headroom
- [ ] Loop playback of a fixed number of bars, with release tails ringing past the loop point
- [ ] Same samples for any buffer size and on every run

## Files

- [x] WAV writer, 16-bit mono
- [x] WAV reader for 16-bit mono files, skipping chunks it does not need and refusing anything else with a reason
- [ ] Tune file reader, with errors that name the line
- [ ] Tune file writer; load-then-save gives the same bytes
- [ ] Render a tune to WAV from the command line, with no window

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
- [x] Envelope checks: the attack climbs in equal steps, reaches 1 when its time is up and stays there; in a file, the loudness of each wave measured in short stretches follows it
- [x] Note name checks: every name from `C0` to `B9`, what is refused, and the pitch of each note
- [x] Oscillator checks for all four waves: pitch, starting point, shape, overtones, false tones of a high square, saw and triangle against plain ones, pitches at the extremes
- [ ] Measured checks still to build: osc 2 pitch and detune, the rest of the envelope, filter, clicks at note end and when a voice is taken, polyphony, headroom, robustness with every knob at its extremes
- [ ] Buffer-size independence and same-song-same-samples
- [ ] Live output equals offline render under `SDL_AUDIODRIVER=dummy`, also while songs are swapped in
- [x] WAV round trip
- [ ] Tune file round trip

## To decide before building the part it affects

- [ ] Window layout
- [ ] Rule for which voice a new note takes
- [ ] Knob defaults and the range of the envelope amount
- [ ] Shape of decay and release: straight lines like the attack, or curves
- [ ] Whether the test tone keeps its fixed 5 ms fades once the envelope has a release
- [ ] How the waves are levelled against each other in the mix: each has the same height now, so a square sounds louder than a sine and a saw or triangle peaks a little under its height
- [ ] What an oscillator does when osc 2's pitch offset takes a high note to half the sample rate or past it; the oscillator needs its pitch below that
- [ ] The range of notes the piano roll and the tune file allow; the note-name reader takes `C0` to `B9`
- [x] WAV sample format: 16-bit mono for now
- [ ] Whether a render lets the last release tail ring out
- [ ] Command-line options for rendering a tune; the wave commands take plain values in a fixed order, and `--attack`, for now
- [ ] Number of undo steps

## Later, not planned now

- More than one instrument
- An LFO for vibrato or filter movement
- Stronger band-limiting, if the false tones left near the top of the range can be heard
- Named options for the plain values of the wave commands, so a length can be given without a pitch
- `info` for stereo files and other sample formats
- `info` showing how the loudness changes over the file, to see an attack without measuring it by hand
- `info` measuring the pitch of a whole long file, not only its first 21.85 s
- Writing long files piece by piece: 600 s at 192000 samples per second now takes 680 MB of memory
