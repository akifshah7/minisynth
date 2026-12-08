#!/usr/bin/env python3
"""Writes a big tune file for timing `minisynth render`.

    python3 tools/big_tune.py scratch/big.txt
    time ./build/minisynth render scratch/big.txt scratch/big.wav

The tune is always the same, so times can be compared from one day to the
next: the longest loop the format allows, 64 bars, at 48 beats per minute,
with 4608 notes, about 15 of the 16 voices sounding throughout, both
filters, resonance, a delay and a reverb. It renders to 327.8 s of sound, a
WAV file of 31.5 MB.
"""
import os
import sys

TEMPO = 48
BARS = 64
BAR = 384  # ticks
NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]

# Semitones above C of root, third, fifth and seventh: Am7, Fmaj7, Cmaj7, G7.
CHORDS = [(9, 12, 16, 19), (5, 9, 12, 16), (0, 4, 7, 11), (7, 11, 14, 17)]


def name(midi):
    return f"{NAMES[midi % 12]}{midi // 12 - 1}"


def notes():
    """(start, length, midi, velocity) for every note, sorted as the format wants.

    The lengths leave room for the 0.3 s release, 23.04 ticks at this tempo,
    so each layer uses the number of voices its comment says and no more.
    """
    found = []
    for bar in range(BARS):
        chord = CHORDS[bar % len(CHORDS)]
        at = bar * BAR
        # Pad: the chord held for the bar. 4 voices.
        for step in chord:
            found.append((at, 360, 48 + step, 0.03))
        # Second pad an octave up, twice a bar. 4 voices.
        for half in range(2):
            for step in chord:
                found.append((at + half * 192, 168, 60 + step, 0.02))
        # Bass in eighths. 1 voice.
        for k in range(8):
            found.append((at + k * 48, 24, 24 + chord[0] + (12 if k % 4 == 3 else 0), 0.05))
        # Arpeggio in sixteenths. 2 voices.
        for k in range(16):
            found.append((at + k * 24, 24, 72 + chord[k % 4], 0.03))
        # Faster arpeggio in thirty-seconds, an octave up. 3 voices.
        for k in range(32):
            found.append((at + k * 12, 12, 84 + chord[(k * 3) % 4] + (12 if k % 8 >= 4 else 0), 0.02))
        # Lead in quarters. 1 voice.
        for k in range(4):
            found.append((at + k * 96, 72, 108 + chord[(k + bar) % 4], 0.03))
    found.sort(key=lambda note: (note[0], note[2]))
    return found


def tune_text():
    lines = [
        "minisynth 1",
        f"tempo {TEMPO}",
        f"bars {BARS}",
        "delay 0.375 0.4",
        "reverb 1.5",
        "",
        "instrument",
        "  osc1_wave saw",
        "  highpass 80",
        "  cutoff 2500",
        "  resonance 0.3",
        "  amp_attack 0.005",
        "  amp_release 0.3",
        "",
    ]
    for start, length, midi, velocity in notes():
        lines.append(f"  note {start} {length} {name(midi)} {velocity}")
    lines.append("end")
    return "\n".join(lines) + "\n"


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: python3 tools/big_tune.py <tune.txt>")
    path = sys.argv[1]
    folder = os.path.dirname(path)
    if folder:
        os.makedirs(folder, exist_ok=True)
    with open(path, "w", newline="\n") as file:
        file.write(tune_text())


if __name__ == "__main__":
    main()
