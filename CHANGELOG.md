# Changelog

## 2026-12-07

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
