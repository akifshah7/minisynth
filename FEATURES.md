# Features

What minisynth is meant to do, ticked when it is built and tested. The reasoning behind each item is in [DESIGN.md](DESIGN.md).

## Sound engine

- [ ] Oscillators: saw, square, triangle, sine, with band-limited saw and square
- [ ] Two oscillators per voice with osc 2 pitch, detune and mix
- [ ] Envelope (attack, decay, sustain, release), used for amp and for filter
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

- [x] `minisynth sine <file.wav> [hz] [seconds] [loudness] [rate]`: a sine with chosen pitch, length, loudness and sample rate; 440 Hz, 1 second, 0.5 and 48000 unless given
- [x] Values out of range are refused with a message and no file is written; the highest pitch follows the sample rate
- [x] 5 ms S-curve fade in and out, so a tone neither starts nor stops with a click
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
- [x] Test-tone checks: pitch, loudness, length, sample rate, no click at either end
- [ ] Measured checks: pitch, detune, envelopes, filter, band-limiting, clicks, polyphony, headroom, robustness
- [ ] Buffer-size independence and same-song-same-samples
- [ ] Live output equals offline render under `SDL_AUDIODRIVER=dummy`, also while songs are swapped in
- [x] WAV round trip
- [ ] Tune file round trip

## To decide before building the part it affects

- [ ] Window layout
- [ ] Rule for which voice a new note takes
- [ ] Knob defaults and the range of the envelope amount
- [x] WAV sample format: 16-bit mono for now
- [ ] Whether a render lets the last release tail ring out
- [ ] Command-line options for rendering a tune; `sine` and `info` take plain values in a fixed order for now
- [ ] Number of undo steps

## Later, not planned now

- More than one instrument
- An LFO for vibrato or filter movement
- Note names such as `C4` for the test tone's pitch, as well as Hz
- Named options for `sine`, so a length can be given without a pitch
- `info` for stereo files and other sample formats
- `info` measuring the pitch of a whole long file, not only its first 21.85 s
- Writing long files piece by piece: 600 s at 192000 samples per second now takes 680 MB of memory
