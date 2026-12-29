# Mega Man X3 decompilation

Mega Man X3 (SNES, USA) as readable, named, documented 65816 source that rebuilds to a byte-identical ROM, plus a C port that behaves the same frame by frame.

You need your own legally obtained ROM. This repo contains no game code or data.

- The plan: [`docs/ROADMAP.md`](docs/ROADMAP.md).
- Rules and environment: `CLAUDE.md`.

## Status

Phases 0 and 1 of 9 done (2026-12-28). The tools work and the ROM rebuilds byte for byte, but only the code reached straight from reset is traced: 198 instructions. The rest is still `db` bytes.

## Setup

1. Install Python 3.12.
2. Put `Mega Man X3 (USA).sfc` (sha1 `b226f7ec59283b05c1e276e2f433893f45027cac`) in the repo root, or set env `MMX3_ROM` to its path.
3. Download asar 1.91 from https://github.com/RPGHacker/asar/releases and put `asar.exe` in `tools/bin/`.
4. Run `pip install -r requirements.txt`.
5. Run `python -m pytest`, then `python tools/check_build.py`. The last line must be `MATCH b226f7ec59283b05c1e276e2f433893f45027cac`.
