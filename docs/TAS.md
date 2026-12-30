# Replaying a tool-assisted speedrun

A TAS file holds only button presses, and they only work if the same frames lag. Our emulator does not lag like Snes9x or BizHawk, so the movie also stores the timing.

## Import a Snes9x run

1. Put Snes9x 1.43 (with Lua), the ROM, the `.smv` and `tools/snes9x/tas_log.lua` in one empty folder.
2. Start Snes9x, load the ROM, run the script, then play the movie from the start. The script writes `tas_log.txt`.
3. Let it run past the end of the movie until the last credits screen, then close it. The script never stops by itself.
4. Cut the log just after the last screen appears (mode `02 06 02 04`).
5. `python -m tools.import_tas tas_log.txt movies/NAME.txt`.
6. Add the authors to `movies/CREDITS.md`.

## Import a BizHawk run

1. Unpack BizHawk 1.11.7 into an empty folder. Add the ROM, the `.bk2` and `tools/bizhawk/tas_log.lua`.
2. Put the Cx4's table in `Firmware/cx4.rom` (below).
3. Start BizHawk once and close it, so it writes `config.ini`. There, set `SNES_InSnes9x` to false (the BSNES core), give `RecentLua` the script's path in `recentlist`, and set `AutoLoad` to true both there and under `CommonToolSettings`, `BizHawk.Client.EmuHawk.LuaConsole`. This version has no `--lua` option.
4. Start `EmuHawk.exe --movie=RUN.bk2 ROM.sfc`. The script opens with it, logs from the first frame, and shows the same lines as the Snes9x one.
5. Go on as in steps 3 to 6 above. 175,000 steps take 3 to 5 hours.

`cx4.rom` is 1,024 numbers of 3 bytes, low byte first, with SHA-1 `A002F4EFBA42775A31185D443F3ED1790B0E949A`. It needs no download, because the numbers are formulas. Each is rounded down after adding 0.000001, and is at most `$FFFFFF`. `i` counts from 0:

| Entries | Number |
| --- | --- |
| 256 | `$800000 / i`, and `$FFFFFF` for the first |
| 256 | `$100000 * sqrt(i)` |
| 128 | `$1000000 * sin(i / 128 * 90 degrees)` |
| 128 | `$800000 * asin(i / 128) / 90 degrees` |
| 128 | `$10000 * tan(i / 128 * 90 degrees)` |
| 128 | `$1000000 * cos(i / 128 * 90 degrees)` |

## Replay it

- `python -m tools.play_tas NAME`: the whole run from power-on. Writes the log to `build/facts/` and a state every 5,000 steps to `build/states/NAME/`.
- `python -m tools.play_tas NAME --parts`: plays the parts between the saved states at the same time. Each part must end on exactly the next saved state. Needs one whole run first.

## Lines in a movie

| Line | Meaning |
| --- | --- |
| `steps` | Play one game step at a time; game logic takes no chip time |
| `wait N`, `press NAMES N` | N steps with these buttons |
| `lag NAMES N` | The interrupt found the game still busy |
| `drop NAMES N` | The interrupt ran but the game did not get a step |
| `cut N` | The background task stops at its Nth late check in the next step |
| `expect ADDR VAL` | RAM must hold this value, or the replay stops |
| `poke`, `hold`, `release` | Write RAM. Never used in a TAS |

## What the timing depends on

| Address | Use |
| --- | --- |
| `$00:8103` | The scheduler waits here for the frame flag `$09CE` |
| `$00:8189` | Late check of the background task |
| `$7E:2027` | Interrupt tests the frame flag |
| `$7E:24D5` | The split-screen interrupt's own tick |
| `$09D6` | Random seed, checked at least every 1,000 steps |

The sound chip must keep its time between steps. X3 jumps to an endless loop at `$00:80F5` if the sound chip does not answer.
