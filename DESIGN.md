# minisynth design

A small software synthesizer with a piano roll. One instrument or several that play together, one fixed-length loop, subtractive synthesis, edited by mouse, rendered live or to a WAV file.

Almost nothing here is built yet; [FEATURES.md](FEATURES.md) tracks what is. The window layout is not designed; see [Not decided yet](#not-decided-yet).

## Scope

### What it does

- **Piano roll**: add, move, resize and delete notes with the mouse, snap to grid, scroll, a playhead, play/stop and loop.
- **Subtractive instruments**, one or more in a tune, each with its own notes and its own sound: two oscillators, a high-pass and a low-pass filter, two envelopes, 18 knobs, 16 voices. They play together and are added up.
- **One delay** for the whole tune, all its instruments together: echoes, with a time and a feedback amount.
- **One simple reverb** for the whole tune, with how long it rings.
- **One fixed-length loop**, a whole number of bars in 4/4. The length can be changed. There is no arrangement view.
- **Render to WAV** with the same engine as live playback, also from the command line with no window. A render plays the loop once and lets the last release, the echoes and the reverb ring out, so the file can be longer than the loop.
- **Save and load** a plain text tune file.
- **Undo**, by keeping copies of the song.

### What it does not do

- No samples, no effect column, no hex commands.
- No patterns or order list.
- No mixer. The instruments of a tune are added up as they are: an instrument has its `volume` knob and no pan, mute or solo, and no delay or reverb of its own.
- No MIDI in or out, no plugins, no audio recording.
- No automation lanes, tempo changes or time-signature changes.
- No effects chain. One delay and one reverb are all.
- No drums: the patch has no noise source.
- Very little text on screen. There is no font library, so every letter is a hand-drawn bitmap.

### How it differs from a simple tracker

| | Simple tracker | minisynth |
|---|---|---|
| A note is | a cell in a row; it lasts until the next event in that channel | an object with start, length, pitch and velocity |
| Polyphony | one note per channel | free; the instrument hands out voices from a fixed pool |
| Sound | samples plus effect commands | oscillators, envelopes and a filter |
| Editing | keyboard, text grid | mouse, on a pitch/time grid |
| Arrangement | patterns plus an order list | one loop |

## Structure

- **The engine knows nothing about SDL.** It is made from a song and fills one block of samples after another, each going on where the last stopped. The samples do not depend on how the song is cut into blocks. It plays the song once through or round and round its loop. Live playback, WAV rendering and the tests all call the same function: a WAV render is the whole song once through, asked for as one block.
- **The instrument is one self-contained object.** It owns its patch and its voices and turns a list of notes into samples. Nothing about the patch or the voice pool is global. A tune has a list of them, as many as its file has, and their outputs are added up. None changes the sound of another.
- **The piano roll edits a list of notes it is given.** It does not reach into the song for "the" note list.
- **The piano roll is drawn into a picture in memory.** The window only copies that picture to the screen, and is the one part that uses SDL. The tests look at the picture and need no window.
- **The window redraws once for everything that is waiting.** It works through all the clicks and mouse movements in its queue, changing the notes, and only then draws the picture and copies it to the screen. A redraw takes longer than a mouse takes to report its next movement, so one for each would leave a dragged note behind the pointer.
- **The delay and the reverb belong to the tune, not to the instrument.** They take all the instruments added up, the delay first and the reverb after it, so the echoes ring too and every instrument gets both.
- **A master level with headroom** sits after the instruments, so 16 voices at full velocity stay inside the output range.

### Window side and audio side

- The window side owns its own song and edits it freely, with no lock held.
- After each edit it takes the SDL audio lock (`SDL_LockAudioDevice`), swaps the new note list into the audio side's song, and releases. The lock is held only for the swap, never during a drag, a redraw or file access.
- No lock-free hand-over.
- **A sounding voice never points into the note list.** When a note starts, the voice copies what it needs: pitch, velocity and when to release. A note that is edited or deleted while it sounds finishes with its old length.
- WAV rendering has no second thread, so none of this applies to it.

## The patch

Two oscillators per voice, mixed, through a high-pass filter and then a low-pass filter, shaped by an amp envelope. A second envelope moves the cutoff of the low-pass.

| Section | Knob | File name | Range and unit |
|---|---|---|---|
| Oscillators | Osc 1 wave | `osc1_wave` | `saw`, `square`, `triangle`, `sine` |
| | Osc 2 wave | `osc2_wave` | same four |
| | Osc 2 pitch | `osc2_pitch` | −12 to +12 semitones |
| | Osc 2 detune | `osc2_detune` | 0 to 50 cents |
| | Mix | `mix` | 0 (all osc 1) to 1 (all osc 2) |
| High-pass | Cutoff | `highpass` | 20 to 18000 Hz |
| Filter | Cutoff | `cutoff` | 20 to 18000 Hz |
| | Resonance | `resonance` | 0 (no peak) to 1 (a peak of 24 dB just under the cutoff) |
| | Envelope amount | `env_amount` | octaves the filter envelope opens the cutoff |
| Amp envelope | Attack | `amp_attack` | 0.001 to 5 seconds |
| | Decay | `amp_decay` | 0.001 to 5 seconds |
| | Sustain | `amp_sustain` | 0 to 1 |
| | Release | `amp_release` | 0.001 to 5 seconds |
| Filter envelope | Attack | `filter_attack` | 0.001 to 5 seconds |
| | Decay | `filter_decay` | 0.001 to 5 seconds |
| | Sustain | `filter_sustain` | 0 to 1 |
| | Release | `filter_release` | 0.001 to 5 seconds |
| Output | Volume | `volume` | 0 to 1 |

### Fixed choices, with no knob

- **Filter**: one 12 dB per octave low-pass, of a kind that stays stable when the cutoff moves fast.
- **High-pass**: 12 dB per octave as well, before the low-pass, with no resonance and no envelope.
- **Velocity** scales loudness only.
- **A repeated note stops the one before.** A note that starts while an earlier note of the same pitch is in its release stops it, as a tracker would: the earlier one falls silent in a straight line over the attack time or 5 ms, whichever is shorter, instead of ringing on under the new one. The new note climbs no faster than the old one falls, so the two are never louder than one. A note that is still held when the same pitch starts again is not stopped, and neither is a note whose pitch is repeated by another instrument. In loop playback the notes of the next pass repeat those of this one: a release that rings past the loop point is stopped by the first note of its pitch in the next pass, which is the note itself at the latest.
- **Saw and square are band-limited** at their edges (polyBLEP or similar), so high notes do not produce false tones. The triangle's corners get the matching treatment.
- **No randomness.** Oscillators always start at the same point in their cycle. The same song renders to the same samples every time.
- **16 voices** for each instrument. When they run out, a new note takes a voice by one fixed rule. In loop playback the notes that still ring from the pass before have their voices until they are silent.
- **Mono engine**, written to both output channels, at 48 kHz.

### Left out of the patch

An LFO for vibrato or filter movement (the first thing to add later), pulse width, noise, glide, unison, filter types other than these two.

## Tune file

Plain text, one item per line.

```
minisynth 1
tempo 120
bars 2
delay 0.375 0.4
reverb 1.5

instrument
  osc1_wave saw
  osc2_wave square
  osc2_pitch 0
  osc2_detune 7
  mix 0.5
  cutoff 800
  resonance 0.3
  env_amount 3
  amp_attack 0.005
  amp_decay 0.2
  amp_sustain 0.7
  amp_release 0.3
  filter_attack 0.001
  filter_decay 0.25
  filter_sustain 0.2
  filter_release 0.3
  volume 0.8

  # note  start  length  pitch  velocity
  note 0   96  C4 0.8
  note 96  96  E4 0.8
  note 192 48  G4 0.6
  note 384 384 C4 0.9
  note 384 384 E4 0.9
  note 384 384 G4 0.9
end

instrument
  osc1_wave sine
  amp_release 0.1

  note 0   384 C2 0.5
  note 384 384 G2 0.5
end
```

### Meaning

- **`minisynth 1`** is the format version and must be the first line. A UTF-8 byte-order mark before it, which editors on Windows often put at the start of a file, is skipped.
- **`tempo`** is in beats per minute. **`bars`** is the loop length. Bars are 4/4.
- **`delay <seconds> <feedback>`** gives the tune echoes, and may be left out for none. The first value is the time from a sound to its echo and from each echo to the next, 0.001 to 2 seconds. The second is the feedback, 0 to 0.9: the level of the first echo against the sound, and of each echo against the one before.
- **`reverb <seconds>`** gives the tune a reverb, and may be left out for none. The value is how long it rings, 0.2 to 10 seconds: the time its tail takes to fall by 60 dB after a sound has stopped.
- **`instrument` … `end`** holds the patch and the notes of one instrument. A tune has one or more of them, one after another, and they play together. Each has its own knobs and its own notes. Instruments have no names: they are told apart by their order in the file. Indentation is only for looks.
- **`note <start> <length> <pitch> <velocity>`**:
  - Start and length are whole ticks, 96 to a beat. A sixteenth is 24, a thirty-second is 12, an eighth-note triplet is 32. The 96 is fixed by the format version.
  - Pitch is a note name with sharps only (`C4`, `F#3`), where `A4` is 440 Hz.
  - Velocity is 0 to 1.
- Knob units are in [the patch table](#the-patch).

### Rules

- An unknown word or a bad value is an error that names the line. Nothing is silently skipped.
- A missing knob takes its default, in each instrument, whatever another instrument gives it. A knob may be given once in each. The program always writes every knob it has built, bar the two below.
- `cutoff` and `highpass` are the exceptions. An instrument with no `cutoff` line has no low-pass, and may not have a `resonance` line. An instrument with no `highpass` line has no high-pass. One with neither is not filtered at all. The program writes neither line for an instrument that has none, and `resonance` only with a `cutoff`; `delay` and `reverb` likewise only for a tune that has them. Each of those lines would change the sound of a tune without it.
- A note must start before the end of the loop; the reader rejects one that does not. A note written to last beyond the end of the loop is cut off there: it sounds as if it had been written to end with the loop. Release tails still ring past the loop point during playback, over the start of the next pass, and so do the echoes of the delay and the tail of the reverb. Each pass begins on the sample the one before ends on. The first pass begins in silence and is the tune once through.
- A line whose first non-space character is `#` is a comment. Comments are whole-line only, because `#` also appears in note names. The program does not keep comments when it saves.
- Instruments are written in the order they were read in. The notes of each are written sorted by start, then pitch.
- Numbers are written in the fewest digits that are read back as exactly the same value.
- Loading a file and saving it again gives the same bytes, for a file the program wrote. A byte-order mark and Windows line endings are read but not written back.

## Testing

There is no sound card and no test library. The sound is checked by measuring samples.

- **Harness**: a hand-written check macro and a few small test programs, run by CTest (`ctest --test-dir build`).
- **Measuring tool**: a short routine that reports how much of one frequency is in a block of samples.
- Tests call the engine directly and render in memory. Almost none need SDL or a file.
- **No reference recordings.** Every sound test is a measured property.

### Measured checks

| Property | Measurement |
|---|---|
| Pitch | A4 with each wave: the strongest frequency is 440 Hz, and osc 2 sits where its semitones and cents say |
| Detune | Two oscillators a few cents apart pulse in loudness at the difference of their frequencies |
| Envelopes | Loudness in short windows: silent before the note, at peak after the attack time, at the sustain level after decay, silent after release |
| Filter | With a saw, harmonics below the cutoff keep their level and those well above fall at about 12 dB per octave; resonance raises those near the cutoff; envelope amount makes the start of a note brighter than the end |
| High-pass | With saws, a note under the cutoff loses its pitch and low overtones at 12 dB per octave, and the overtones over the cutoff keep their level |
| Delay | A single short note comes back one delay time later, again and again, each echo at the feedback times the level of the one before; echoes add to whatever they land on |
| Reverb | The tail of a single short note takes the reverb time to fall by 60 dB, give or take a tenth, and falls evenly on the way; the note itself is untouched until the tail begins |
| Band-limiting | A high saw note has little energy where false tones would land, and clearly less than a naive saw |
| Clicks | No large jump between neighbouring samples at note end, when a voice is taken or when a repeated note stops the one before |
| Repeated notes | The same note twice in a row is no taller than one; the first is gone 5 ms after the second starts, and from there the sound is the second alone |
| Polyphony | A chord contains all its fundamentals; the 17th note takes the voice the rule says |
| Instruments | Two or three instruments together are each alone, added up sample for sample; each keeps its own wave, filters, envelope and voices; the delay and the reverb take them added up |
| Headroom | 16 voices at full velocity stay inside the output range |
| Robustness | No invalid numbers with every knob at its extremes |

### Whole-engine checks

- **Buffer-size independence**: the same song rendered in blocks of 37, 64, 512 or 4096 samples gives identical output, bit for bit, including across the loop point. It is also identical to the song worked out with no blocks at all, each note in turn from its first sample to its last.
- **Same song, same samples**: two renders are identical.
- **Live equals offline**: play under `SDL_AUDIODRIVER=dummy`, keep what the callback produced, and compare it with the offline render of the same stretch.
- **Swap under load**: the same, while songs are swapped in rapidly, to exercise the lock.

### Files

- **WAV writer**: write a file into `scratch/`, read the header and samples back by hand, compare with what went in.
- **Tune file**: load-then-save gives the same bytes; each kind of bad line is rejected with its line number.

### Window

- **Piano roll**: draw into memory and check pixels: each note where its start, length and pitch put it, and nothing else in a note's colour.
- **The window itself**: opened and closed under SDL's dummy video driver, which needs no screen. That what is on the screen is the picture is checked by hand, with a screenshot under `xvfb-run`.

### What the tests cannot say

Whether it sounds good. The numbers cover pitch, loudness, brightness and the absence of clicks and false tones. Judging the sound means copying a rendered WAV to a machine with speakers.

## Not decided yet

- The window layout: where the knobs sit relative to the roll, and how much text there is.
- How the window shows a tune with more than one instrument, and how one of them is chosen to edit.
- The rule for which voice a new note takes when all 16 are busy.
- Default values for the knobs, and the range of `env_amount`.
- The WAV sample format. It is 16-bit mono for now.
- The command-line options for rendering a tune.
- How many undo steps are kept.
