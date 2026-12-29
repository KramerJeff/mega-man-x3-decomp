# Mega Man X3 decompilation

Mega Man X3 (SNES, USA) as readable, named, documented 65816 source that rebuilds to a byte-identical ROM, plus a C port that behaves the same frame by frame.

You need your own legally obtained ROM. This repo contains no game code or data.

- The plan: [`docs/ROADMAP.md`](docs/ROADMAP.md).
- Rules and environment: `CLAUDE.md`.

## Status

All 9 phases done (2026-12-29).

- The whole game runs in C. It matches the ROM on every frame of all 26 short movies and on every step of a full speedrun: [`docs/systems/c_port.md`](docs/systems/c_port.md). To play it, run `python -m tools.play_port --build`, then `build/port/play/mmx3.exe` with the path of your ROM.
- The ROM rebuilds byte for byte. 106,975 instructions are traced, including every one seen running except one known quirk (`docs/ROADMAP.md`, Phase 3). The Cx4 chip's program is source too. The packed graphics are 218 asset files, cut from your ROM by the build. The sound driver, songs, effects and samples are source: `docs/systems/sound.md`.
- All 6,485 routines have a name, in 359 files by system and object. Start with `docs/systems/source_map.md`. Every note was checked by a second reader; what is still open is in `docs/OPEN_ISSUES.md`.
- Data pointers are labels. With an extra byte in every bank but one, the game plays the full speedrun and all 26 short movies the same. Formats: `docs/systems/data_formats.md`.
- The game runs in our own test emulator, which logs every instruction and pointer it uses.
- A whole tool-assisted speedrun replays from power-on to the last credits screen: `python -m tools.play_tas tas_1923m`. Authors: `movies/CREDITS.md`.

## Setup

1. Install Python 3.12.
2. Put `Mega Man X3 (USA).sfc` (sha1 `b226f7ec59283b05c1e276e2f433893f45027cac`) in the repo root, or set env `MMX3_ROM` to its path.
3. Download asar 1.91 from https://github.com/RPGHacker/asar/releases and put `asar.exe` in `tools/bin/`.
4. Run `pip install -r requirements.txt`.
5. Install LLVM (for `clang`) and Visual Studio's C++ tools. Put the source of LakeSnes (https://github.com/elzo-d/LakeSnes, commit `9db90b86e46a377609305e298dd92d71cd1d4c8a`) in `build/lakesnes_src/`. The tests build our test emulator from it.
6. Run `python -m pytest`, then `python tools/check_build.py`. The last line must be `MATCH b226f7ec59283b05c1e276e2f433893f45027cac`.
