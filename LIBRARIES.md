# What is on this machine

Nothing can be downloaded, so this is the full list. These are options, not decisions.

- g++ 13 (C++17 and C++20), CMake 3.28, Ninja, Make, pkg-config
- SDL2 2.30 (`pkg-config sdl2`): windows, mouse and keyboard events, putting pixels on screen, and an audio output
- ALSA headers (`pkg-config alsa`) and Xlib headers, if SDL2 is not wanted
- No test library, no audio or DSP library, no WAV or MIDI library, no font library

There is no sound card and nobody can listen. With `SDL_AUDIODRIVER=dummy` SDL opens an audio device that plays into nothing, which is enough to run live playback; what the synth produces is checked from the samples and from WAV files.

For trying a window without a real screen: `xvfb-run`, `xdotool` (mouse and keys), `xwd` and ImageMagick `convert` (screenshots).

The sound making, the WAV writing and everything else that is the point of the program is written by hand.
