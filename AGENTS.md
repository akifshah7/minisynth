# Working in this repo

- Keep everything inside this folder. No files, sample data, scripts or builds in `/tmp` or the home folder. Use `scratch/` (git-ignored) for throwaway files such as rendered WAV files, keep it under 40 MB, and empty it when you are done.
- Build into `build/` only (`cmake -S . -B build -G Ninja && cmake --build build`), and run the program from there.
- This machine is offline. Nothing can be installed or downloaded; `LIBRARIES.md` lists what is here.
- There is no real screen and no sound card. Start anything that opens a window under `xvfb-run -a`, and anything that plays sound with `SDL_AUDIODRIVER=dummy`.
- Do not read files outside this folder, including saved command output under `~/.local`. If output was cut off, run the command again with less output (`| head`, `| tail`, `| grep`).
- Before every reply ends, `scratch/` must be empty again and nothing you started may still be running: no test, benchmark or stress program left in the background, and no data files left behind. A file left there, or still being written, spoils the whole session.
