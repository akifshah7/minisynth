# minisynth

A small software synthesizer in C++, with a piano roll. It plays a tune file into a WAV file, shows the notes of a tune in a window where they can be changed with the mouse and saved, writes test tones, and summarises a WAV file.

It makes sound into files only. The window does not play, so a tune is heard by rendering it and playing the WAV file.

- [Build](#build)
- [Commands](#commands)
- [The tune file](#the-tune-file)
- [The window](#the-window)
- [Tests](#tests)
- [More to read](#more-to-read)

## Build

It needs g++ with C++17, CMake 3.20 or later, Ninja, pkg-config and SDL2. Nothing else: the sound, the WAV files and the drawing are written by hand.

    cmake -S . -B build -G Ninja      # optimised; add -DCMAKE_BUILD_TYPE=Debug for a build for a debugger
    cmake --build build
    ./build/minisynth                 # prints its version
    ./build/minisynth --help          # every command, the tune file and the window, in short

## Commands

| Command | What it does |
|---|---|
| `minisynth render <tune.txt> <file.wav>` | Plays a tune file once through into a WAV file |
| `minisynth open <tune.txt>` | Shows the notes of a tune file as a piano roll in a window |
| `minisynth sine <file.wav> [pitch] [seconds] [loudness] [rate] [--attack <seconds>]` | Writes a test tone; `square`, `saw` and `triangle` are the same with another wave |
| `minisynth info <file.wav>` | Prints the length, peak and strongest pitch of a WAV file |
| `minisynth --help` | Prints the commands, the tune file and the window; `-h` is the same |

Every command ends with 0 when it worked, 1 when a file could not be read or written or no window could be opened, and 2 when its arguments are wrong. WAV files are 16-bit mono. The examples below write into `scratch/`, which Git ignores; make it first with `mkdir -p scratch`.

### render

    ./build/minisynth render tunes/scale.txt scratch/scale.wav
    ./build/minisynth render tunes/duet.txt scratch/duet.wav

- All the instruments of the tune play together, at 48000 samples per second.
- The file is the loop once through, and as much longer as the last note takes to die away, with its echoes and its reverb. `render` says how much that is.
- A tune that is not a tune file is refused with the number of the line that is wrong, and no file is written.
- A tune in which an instrument would sound more than 16 notes at once is refused, with the line of the 17th.
- Notes that add up past full scale are clipped in the file, and `render` warns that they were. Nothing turns a loud tune down: lower the velocities, the resonance, the feedback of the delay or the time of the reverb.

The tunes in `tunes/` each show one thing:

| Tune | What is in it |
|---|---|
| `scale.txt` | Notes one after another, with an attack and a release |
| `chords.txt` | Notes that sound together |
| `bass.txt` | `cutoff` and `resonance`: notes through the low-pass filter |
| `octaves.txt` | `highpass`: the low notes lose their low part |
| `echo.txt` | `delay`: one short note and its echoes |
| `room.txt` | `reverb`: one short note and its tail |
| `duet.txt` | Two instruments, a bass and a lead, each with its own sound |

### open

    ./build/minisynth open tunes/chords.txt

Opens [the window](#the-window) on the tune. It prints a line when the window is up, a line for each note that is added, moved, stretched or deleted, and a line for each save. It ends when the window is closed.

### sine, square, saw, triangle

    ./build/minisynth sine scratch/sine440.wav                # one second of a 440 Hz sine
    ./build/minisynth sine scratch/c4.wav 261.63              # the pitch, in Hz
    ./build/minisynth sine scratch/cs3.wav C#3                # or as a note name
    ./build/minisynth square scratch/long.wav 440 2.5         # then the length in seconds
    ./build/minisynth saw scratch/loud.wav 440 1 0.8          # then the loudness
    ./build/minisynth triangle scratch/cd.wav 440 1 0.5 44100 # then the samples per second
    ./build/minisynth sine scratch/slow.wav A4 1 --attack 0.05

The values come in that order, so a later one needs those before it.

| Value | Range | Unless given |
|---|---|---|
| pitch | A number of Hz above 0 and below half the sample rate, or a note name from `C0` to `B9`: capital letter, sharps only, `A4` at 440 Hz | 440 |
| seconds | 0.001 to 600 | 1 |
| loudness | 0 to 1, the height of the wave against full scale | 0.5 |
| rate | 8000 to 192000 samples per second, a whole number | 48000 |
| `--attack <seconds>` | 0.001 to 5 | none |

The tone is faded in and out over 5 ms, so it neither starts nor stops with a click. With `--attack` the start climbs in a straight line over that time in place of the fade in. A value out of range is refused with a message, and no file is written.

### info

    ./build/minisynth info scratch/scale.wav

Prints the sample rate, the length, the peak and the strongest pitch with its level. It reads 16-bit mono WAV files, the kind `minisynth` writes, and says so when the pitch is unsure: a silent file, too few cycles, or only the start of a long file measured.

## The tune file

Plain text, one item to a line.

```
minisynth 1
tempo 120
bars 2
delay 0.375 0.4
reverb 1.5

# A lead: saws through a low-pass filter.
instrument
  osc1_wave saw
  cutoff 800
  resonance 0.3
  amp_attack 0.005
  amp_release 0.3

  # note  start  length  pitch  velocity
  note 0   96  C4 0.15
  note 96  96  E4 0.15
  note 192 48  G4 0.1
  note 384 384 C4 0.1
  note 384 384 E4 0.1
  note 384 384 G4 0.1
end

# A bass: sines, with a short release.
instrument
  osc1_wave sine
  amp_release 0.1

  note 0   384 C2 0.15
  note 384 384 G2 0.15
end
```

| Line | What it is | Range | Unless given |
|---|---|---|---|
| `minisynth 1` | The first line of every tune file: the format of the file, not the version of the program | | needed |
| `tempo <beats per minute>` | The tempo | 20 to 400 | needed |
| `bars <count>` | The length of the loop, in bars of 4 beats | 1 to 64 | needed |
| `delay <seconds> <feedback>` | Echoes of everything the tune plays: the time from a sound to its echo and from each echo to the next, and the level of each echo against the one before | 0.001 to 2, and 0 to 0.9 | no echoes |
| `reverb <seconds>` | A reverb over everything, echoes included: the time its tail takes to fall by 60 dB | 0.2 to 10 | no reverb |
| `instrument` | Begins an instrument. A tune has one or more, and they play together | | one is needed |
| `osc1_wave <wave>` | The wave of the instrument | `saw`, `square`, `triangle`, `sine` | `saw` |
| `highpass <Hz>` | A high-pass filter, 12 dB per octave | 20 to 18000 | no high-pass |
| `cutoff <Hz>` | A low-pass filter, 12 dB per octave | 20 to 18000 | no low-pass |
| `resonance <amount>` | How far the low-pass raises what lies near its cutoff: a peak of 24 dB at 1. Only in an instrument with a `cutoff` | 0 to 1 | 0 |
| `amp_attack <seconds>` | How long each note takes to reach its level | 0.001 to 5 | 0.005 |
| `amp_release <seconds>` | How long each note takes to die away after its length | 0.001 to 5 | 0.3 |
| `note <start> <length> <pitch> <velocity>` | A note of the instrument | see below | |
| `end` | Ends the instrument | | |

A note:

- **Start and length** are whole ticks, 96 to a beat: a sixteenth is 24, an eighth-note triplet is 32.
- **Pitch** is a note name from `C0` to `B9`, with a capital letter and sharps only (`C4`, `F#3`). `A4` is 440 Hz and `C4` is middle C.
- **Velocity** is its loudness, 0 to 1: the height of its wave.

Rules:

- After the first line the order is free. The knobs and notes of an instrument go between its `instrument` and its `end`; the tempo, the bars, the delay and the reverb go outside. Indentation is only for looks.
- Each of the tempo, the bars, the delay and the reverb may be given once, and each knob once in each instrument.
- A line whose first character other than spaces is `#` is a comment, and an empty line is skipped. Anything else that is not in the table is refused, with the number of its line.
- A note must start before the end of the loop. One written to last beyond it is cut off there.
- An instrument sounds up to 16 notes at once, counting those that are still dying away. Each instrument has 16 of its own.
- A note that starts while an earlier note of the same pitch in the same instrument is dying away stops it.
- A byte-order mark at the start of the file and Windows line endings are read.

## The window

`minisynth open <tune.txt>` shows the notes of the tune's first instrument: time runs to the right, with the whole loop across the window, and pitch runs upward, one row to a semitone, with a keyboard down the left side. A red dot marks middle C. The lines mark bars, beats and sixteenths.

| Mouse or key | What it does |
|---|---|
| Left click on an empty place | Adds a note a sixteenth long, on the sixteenth and in the row of the click, at velocity 0.8 |
| Drag a note | Moves it, by whole sixteenths and from row to row, as far as the edges of the loop and of the rows |
| Drag the right end of a note, its last 6 pixels | Makes it longer or shorter by whole sixteenths, no shorter than one and no further than the end of the loop |
| Right click on a note | Deletes it |
| Ctrl+S | Writes the tune back to its file |
| Escape, or closing the window | Quits, without asking |

- **Saving** writes the whole tune: the notes as they are in the window, and the other instruments, the tempo, the bars, the delay and the reverb as they were read. It writes the file afresh, so the comments of a file that was typed are gone, and so are a byte-order mark and Windows line endings. The tune plays as it did.
- **A `*` at the end of the title** says there are changes that are not saved. It goes after a save that worked. If the file could not be written it stays, and `open` prints why.
- **Changes that are not saved are lost** when the window closes.
- There is no undo.
- Only the first instrument of a tune is shown and can be changed.
- The rows are fitted to the notes of the tune when it opens, and the window cannot be scrolled or resized.
- The window makes no sound.

On a machine with no screen, `open` runs under `xvfb-run`, and a screenshot shows what is in the window. `xdotool` can click and drag in it first, here a click on the pixel 700 across and 150 down and then a drag of the note that adds to 770 across and 230 down; `click 3` is a right click and `key ctrl+s` saves:

    xvfb-run -a sh -c './build/minisynth open tunes/chords.txt & sleep 1; id=$(xdotool search --name "^minisynth - "); xdotool mousemove --window $id 700 150 click 1 sleep 0.2 mousedown 1 mousemove --window $id 770 230 sleep 0.2 mouseup 1; sleep 0.5; xwd -silent -id $id | convert xwd:- scratch/chords.png; kill $!'

## Tests

    ctest --test-dir build

Thirteen test programs, with no test library and no sound card: the sound is checked by measuring samples. Some write files into `scratch/` and remove them again.

To time a render, `tools/big_tune.py` writes a long tune that is the same every time: 64 bars at 48 beats per minute, 4608 notes, about 15 voices sounding throughout, both filters, a delay and a reverb. It needs Python 3. The WAV file is 31.5 MB, so delete both files afterwards:

    python3 tools/big_tune.py scratch/big.txt
    time ./build/minisynth render scratch/big.txt scratch/big.wav
    rm scratch/big.txt scratch/big.wav

## More to read

- [DESIGN.md](DESIGN.md) is the design the program was begun from. It describes more than this version does: live playback, a second oscillator, more envelope and filter knobs and an undo are in the design and not in the program.
- [FEATURES.md](FEATURES.md) lists what is built and tested, what is not, and what was decided on the way.
- [CHANGELOG.md](CHANGELOG.md) has each step, with what was measured.
- [LIBRARIES.md](LIBRARIES.md) lists what was on the machine it was built on.
