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

- [ ] WAV writer
- [ ] Tune file reader, with errors that name the line
- [ ] Tune file writer; load-then-save gives the same bytes
- [ ] Render a tune to WAV from the command line, with no window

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

- [ ] Check macro and test programs run by CTest
- [ ] Routine that measures how much of one frequency is in a block of samples
- [ ] Measured checks: pitch, detune, envelopes, filter, band-limiting, clicks, polyphony, headroom, robustness
- [ ] Buffer-size independence and same-song-same-samples
- [ ] Live output equals offline render under `SDL_AUDIODRIVER=dummy`, also while songs are swapped in
- [ ] WAV and tune file round trips

## To decide before building the part it affects

- [ ] Window layout
- [ ] Rule for which voice a new note takes
- [ ] Knob defaults and the range of the envelope amount
- [ ] WAV sample format, and whether a render lets the last release tail ring out
- [ ] Command-line options
- [ ] Number of undo steps

## Later, not planned now

- More than one instrument
- An LFO for vibrato or filter movement
