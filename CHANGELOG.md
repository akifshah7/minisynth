# Changelog

## 2026-12-07

Design only; no code changed.

- Added `DESIGN.md`: scope compared with a simple tracker, program structure, the 17-knob patch, the tune file format, and the testing plan.
- Added `FEATURES.md`: checklist of planned features and of design questions still open.
- Decided: one subtractive instrument, one fixed-length loop, note list handed to the audio side by a swap under the SDL audio lock, tune files in ticks and note names, sound tested by measured properties with no reference recordings.
