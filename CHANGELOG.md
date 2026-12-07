# Changelog

## 2026-12-07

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
