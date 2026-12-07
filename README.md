# minisynth

A small software synthesizer with a piano roll, in C++. So far it can only write a sine, square, saw or triangle test tone to a WAV file and summarise a WAV file; [FEATURES.md](FEATURES.md) tracks what is built.

    cmake -S . -B build -G Ninja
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
    ./build/minisynth info scratch/cd.wav         # length, peak and pitch of a WAV file
    ctest --test-dir build
