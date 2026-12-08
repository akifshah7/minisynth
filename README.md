# minisynth

A small software synthesizer with a piano roll, in C++. So far it can only write a sine, square, saw or triangle test tone to a WAV file, play a tune file of notes and chords into a WAV file, with one instrument or several that each have their own sound, through a high-pass filter and a low-pass filter with resonance and with the echoes of a delay and the tail of a reverb if the tune asks for them, show the notes of a tune file as a piano roll in a window where they can be added, moved, stretched and deleted with the mouse but not yet saved or heard, and summarise a WAV file; [FEATURES.md](FEATURES.md) tracks what is built.

    cmake -S . -B build -G Ninja                  # optimised; add -DCMAKE_BUILD_TYPE=Debug for a build for a debugger
    cmake --build build
    ./build/minisynth sine scratch/sine440.wav    # one second of a 440 Hz sine, faded in and out over 5 ms
    ./build/minisynth sine scratch/c4.wav 261.63  # the same at a pitch of your choice, in Hz
    ./build/minisynth sine scratch/cs3.wav C#3    # or as a note name: capital letter, sharps only, C0 to B9
    ./build/minisynth sine scratch/long.wav 440 2.5   # pitch, then length in seconds
    ./build/minisynth sine scratch/loud.wav 440 1 0.8 # then loudness, 0 to 1 of full scale
    ./build/minisynth sine scratch/cd.wav 440 1 0.5 44100   # then samples per second
    ./build/minisynth sine scratch/slow.wav A4 1 --attack 0.05   # climb to full loudness over 50 ms instead of the fade in
    ./build/minisynth square scratch/square.wav 261.63 2.5   # a square wave instead; same values as sine
    ./build/minisynth saw scratch/saw.wav 261.63 2.5         # or a saw
    ./build/minisynth triangle scratch/tri.wav 261.63 2.5    # or a triangle
    ./build/minisynth render tunes/scale.txt scratch/scale.wav   # play a tune file: notes with an attack and a release
    ./build/minisynth render tunes/chords.txt scratch/chords.wav # notes that sound together are added up
    ./build/minisynth render tunes/bass.txt scratch/bass.wav     # a tune with cutoff and resonance lines: its notes go through the low-pass filter
    ./build/minisynth render tunes/octaves.txt scratch/octaves.wav   # a tune with a highpass line: the low notes lose their low part
    ./build/minisynth render tunes/echo.txt scratch/echo.wav     # a tune with a delay line: one short note and its echoes
    ./build/minisynth render tunes/room.txt scratch/room.wav     # a tune with a reverb line: one short note and its tail
    ./build/minisynth render tunes/duet.txt scratch/duet.wav     # a tune with two instruments: a bass and a lead, each with its own sound
    ./build/minisynth open tunes/chords.txt       # the notes of a tune file as a piano roll, in a window; Escape closes it
                                                  # of a tune with more than one instrument it shows the first
                                                  # a click on the grid adds a sixteenth note, dragging a note
                                                  # moves it, dragging its right edge stretches it and a right
                                                  # click on it deletes it; all four are printed but not saved
    ./build/minisynth info scratch/cd.wav         # length, peak and pitch of a WAV file
    ctest --test-dir build

On a machine with no screen, `open` runs under `xvfb-run`, and a screenshot shows what is in the window. `xdotool` can click and drag in it first, here a click on the pixel 700 across and 150 down and then a drag of the note that adds to 770 across and 230 down; `click 3` is a right click:

    xvfb-run -a sh -c './build/minisynth open tunes/chords.txt & sleep 1; id=$(xdotool search --name "^minisynth - "); xdotool mousemove --window $id 700 150 click 1 sleep 0.2 mousedown 1 mousemove --window $id 770 230 sleep 0.2 mouseup 1; sleep 0.5; xwd -silent -id $id | convert xwd:- scratch/chords.png; kill $!'

To time a render, `tools/big_tune.py` writes a long tune that is the same every time: 64 bars at 48 beats per minute, 4608 notes, about 15 voices sounding throughout, both filters, a delay and a reverb. It needs Python 3. The WAV file is 31.5 MB, so delete both files afterwards:

    python3 tools/big_tune.py scratch/big.txt
    time ./build/minisynth render scratch/big.txt scratch/big.wav
    rm scratch/big.txt scratch/big.wav
