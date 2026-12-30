# Roadmap

Goal: Mega Man X3 (USA) as named, documented 65816 source that rebuilds to a byte-identical ROM, then a C port that behaves the same frame by frame.

Done means all of these hold:

- `python tools/check_build.py` prints `MATCH b226f7ec59283b05c1e276e2f433893f45027cac`.
- Every routine and data label has a real name. Branch targets inside a routine are local labels.
- Every pointer is a label, so a bank can grow by one byte and the game plays the same.
- The Cx4 program and the sound driver are source, not `db` bytes.
- The source is split into files by game system, with one checked note per system.
- The whole game runs in C and matches the ROM on every frame of a full playthrough.

## What we know about the ROM

Measured on 2026-12-28 from the ROM in the repo root.

| Fact | Value |
| --- | --- |
| File | `Mega Man X3 (USA).sfc`, 2,097,152 bytes, no copier header |
| sha1 | `b226f7ec59283b05c1e276e2f433893f45027cac` |
| CRC32 | `FA0FE671` |
| Checksum | `$4055`, and the header agrees. The ROM fills its 2 MB, so nothing is mirrored |
| Mapping | LoROM, header at `$00:7FC0` in the file, 64 banks |
| Chip | Cx4 (chipset byte `$F3`, sub-type `$10`) |
| Save RAM | None |
| Reset | `$00:8000` |
| NMI, IRQ | `$00:1FF3`, `$00:1FF7`. Every other vector is `$00:1FFB`. Each is 4 bytes higher than in X2 |
| Code run from RAM | Reset copies about `$624` bytes from `$08:8000` to `$7E:2000`, and 12 bytes of vector jumps from `$06:8075` to `$1FF3` |

### What X3 shares with X2

| Part | Result | What it means |
| --- | --- | --- |
| Sound driver, `$09:8148` | All 2,783 bytes are the same | X2's driver source, names and C port should work unchanged |
| Cx4 program, `$02:8000` | 7,678 of 7,680 bytes are the same. `$02:9076` and `$02:9588` hold `$08`, not `$28` | X2's Cx4 tools, names and C port come over. The two bytes are the bank of the wireframe points |
| Graphics packing | X2's format. The list at `$06:F732` has 221 entries of 5 bytes (long pointer, size). All 221 unpack to their exact size | Solved. The 218 different streams fill banks `$1A` to `$2A` with no gap or overlap between them |
| Routines | Of 811 logged X2 stretches of 8 or more instructions, 192 (24%) are in X3 with only addresses changed. 61 more (8%) differ only in operands | Match first, then name. Most of the game is still new work |
| Bank `$09` | 87% of its bytes are in X2 | Sound data |
| Bank `$0B` | All of it is in X2, at another place | Sound data |
| Banks `$2D`, `$2E` | About 45% in both X1 and X2 | Shared graphics or data. Not checked |

Banks move between games. Most matches stay in bank `$00` or `$01`, but X2's bank `$08` code is now in `$04`, and bank `$2A` code is in `$01` and `$02`. One X2 bank `$01` group is in `$39`. So code also sits in the high banks: do not assume X2's bank map.

The routine figures cover only code that X2's movies ran, and skip 1,619 shorter stretches. Treat them as a guide.

### What is new in X3

This is general knowledge of the game, not yet read from the code.

- Zero can be called in and played, with his own weapons and a way to lose him for good.
- Bit, Byte and Vile appear in the stages, and how they are beaten changes later bosses.
- Four ride armours, armour upgrades, four chips and the gold armour.
- Passwords must hold all of that.

These are the places where X2 will help least, and where movies need extra branches.

### Outside sources

- https://wiki.superfamicom.org/mega-man-x3 describes the graphics list and packing. We checked it against the ROM.
- https://www.tcrf.net/Mega_Man_X3_(SNES) refuses automated reading. Read it by hand for unused content before Phase 7.
- No public X3 disassembly or recomp turned up in a quick search. X2's cross-check against a recomp has no X3 version.

## Lessons from X1 and X2

| Lesson | What X3 does |
| --- | --- |
| X1 and X2 were ported to C with no full playthrough to check them. X1 then imported a TAS: it found three C port bugs that 99 other movies had missed, and now matches on all 136,572 frames. X2 still has none. | Phase 2 imports TAS runs, so nobody has to play. |
| X1 logged the real game late and had to go back over 732 data-bank guesses. X2 logged first and had none left. | The logging emulator runs before deep tracing. |
| X2's tools already handle RAM code, the Cx4, paired pushes, typed pointers and local labels. | Port X2's final tools, not X1's. |
| Names copied by eye would be wrong. X2 shared under 15% with X1, so it copied nothing. | X3 shares more. A tool proves each match before a name comes over. |
| 60 of 191 X1 enemy notes were wrong because only helpers were read. | Read every state before writing the note. A second reader checks it. |
| X1 left 49 enemies unnamed until it compared pictures. | Render every object first, then name. |
| Pointers missed in data broke shifted builds. | `play_shifted` runs at the end of every data wave. |
| X2's C port matches all movies, but about 90 routines still differ in random states, partly from impossible states made by the checker. | Start from X2's newest checker. Log each difference as it appears. |
| Unused hints and unknown keys hid mistakes. | Strict hints are part of the gate from Phase 1. |

## Phases

Times are agent working time. They are estimates from X2's commit times: phases 1 to 8 took about 6 hours and the C port about 11.5. X3 has a third more ROM and more systems. Total: about 21 to 29 hours, with no playing by hand.

Every phase ends with the gate passing and gets its own branch.

| Phase | Result | Time |
| --- | --- | --- |
| 0 | Roadmap and rules | done |
| 1 | Tools; ROM rebuilds | done |
| 2 | Emulator logs, TAS runs and movies | done |
| 3 | All code traced | done |
| 4 | Cx4 source | done |
| 5 | Typed data, banks can move | done |
| 6 | Sound source | done |
| 7 | Names, files, notes | done |
| 8 | Audit | done |
| 9 | C port | done |
| 10 | Open issues closed | done |

### Phase 0: roadmap (2026-12-28)

`.gitignore`, `CLAUDE.md`, `README.md` and this file.

### Phase 1: tools (done 2026-12-28)

Result: 36 tools with their tests. The ROM rebuilds from a trace of the reset vector alone: 198 instructions, 2 stops, 0 conflicts. The Cx4 and sound tools came over here too, because the tracer and emitter import them. Left for later: the tests that log from the emulator (Phase 2) and the C port count in `progress` (Phase 9). `suggest` now drops a table at its first bad entry, because the old way took over two minutes on an untraced ROM.

Copy the tools from X2's last commit, `4d5e612`. X2 still has open work on `phase-9-port`, mostly the C checker and port. Take that in Phase 9, once it is committed.

1. `rom` (X3 name, sha1, `MMX3_ROM`, 2 MB, no mirrored checksum), `opcodes`, `decode`.
2. `hints`, `validate_hints`, `trace`, `structs`, `hardware`, `ram_code`.
3. `emit`, `emit_data`, `layout`, `symbols`, `rename_symbols`, `check_build`.
4. `suggest`, `name_queue`, `report`, `progress`.
5. Each tool's test file comes over first and must fail before the tool does.

Known X2-only values: the ROM size `0x180000` in `tools/rom.py`, `tools/port.py`, `tools/check_port.py`, `host/console.c`, `host/facts.c`, `host/origin.c`, `port/host/shadow.c` and `port/include/chip.h`, and every `mmx2` name. Leave the config and symbol files behind.

Exit: `check_build` prints `MATCH` from a trace of the reset vector alone.

### Phase 2: ground truth from play (done 2026-12-28)

Result: the 1923M TAS replays from power-on to the last credits screen. All 179,169 steps match Snes9x on random seed, stage, mode and player position. With 11 short movies and a random explorer in all 15 stages, 74,697 instructions are logged in `config/logged_code.txt`. How to import and replay a run: `docs/TAS.md`.

Still open. The trace now shows which code never ran, so these can be aimed at it:

- the Vile fights, and every way to beat Bit and Byte except the one the TAS uses;
- the ride armours;
- the BizHawk run 3247M (3241M came in Phase 10);
- exploring deeper: 60 seconds a stage on a busy computer found only 21 to 75 places.

Learned: X3 sets the stage to `$0F` while it shows the boss card, so a movie must poke `$1FAE` once, not hold it.

| Address | Meaning |
| --- | --- |
| `$1FAE` | stage (`$0F` boss card, `$10` weapon get and logos) |
| `$1FAF` | fortress progress; `05` at a stage clear starts the ending |
| `$1FB2` | bit `$40` Zero is lost; bit `$80` probably his saber |
| `$1FB4`, `$1FB7`-`$1FBA` | lives; the four sub tanks, with `$80` set when owned |
| `$1FBC` | weapon energy, 8 words |
| `$1FD1`, `$1FD2`, `$1FD3` | armour; most health; opening done |
| `$1FD7` | ride armours (low half), chips (high half) |
| `$1FD8` | beaten: Bit `$03`, Byte `$0C`, Vile `$30` |
| `$1FDA` | bosses beaten again in the fortress |

1. Port `host/` (LakeSnes with our Cx4 core), `play`, `movie`, `logged`, `facts`, `explore`, `stages`.
2. Pass the game's own Cx4 self-test, if X3 has one, and reach the title screen.
3. Import full runs from TAS files, as described below. No one has to play.
4. Make short movies: attract mode, options, right and wrong passwords, deaths, game over, every stage, each ride armour, each way to beat Bit, Byte and Vile, Zero called, Zero lost, and every ending. A TAS never shows most of these.
5. Fallback, only if no TAS stays in step: a window that records a person playing. X1 has one (`port/host/window.c`, `movie.c`) that saves, replays and resumes.

#### Full runs from TAS files

A TAS (tool-assisted speedrun) is a file of button presses for a whole game. TASVideos lists its Mega Man X3 runs for a ROM with the same sha1 as ours.

| Order | Run | Length | Made in | Why |
| --- | --- | --- | --- | --- |
| 1 | [1923M](https://tasvideos.org/1923M), agwawaf | 43:12 | Snes9x 1.43, `.smv` | Best ending, nearly all items. Same emulator as X1's import, so it is the least new work |
| 2 | [3241M](https://tasvideos.org/3241M), Hetfield90, nrg_zam and GlitchMan | 42:16 | BizHawk 1.11.7, `.bk2` | 100% items |
| 3 | [3247M](https://tasvideos.org/3247M), GlitchMan and Hetfield90 | 37:55 | BizHawk 1.11.7, `.bk2` | Few upgrades, takes the Z-Saber |

Button presses alone are not enough. A TAS depends on which frames lag, and our emulator does not lag on the same frames. X1 solved this in commit `439e4fa` (`tas-support` branch). X3 does the same:

1. Play the TAS in the emulator it was made in, with a script that logs each game step: the pad, whether the frame lagged, and the random seed. Start from X1's `tools/snes9x/tas_log.lua`. Its addresses are X1's; find X3's in the interrupt, scheduler and joypad code.
2. Port `tools/import_tas.py` and its tests. It turns the log into a movie with `lag` and `drop` frames, `cut` where a task was interrupted, and `expect` checks on the random seed.
3. Teach the movie player those lines. The emulator then runs in the mode where game logic takes no time, and lags only where the movie says so.
4. A failed `expect` stops the run at once and names the frame. Fix the cause. Never poke RAM to get back in step.
5. For the BizHawk runs, write the same log script for BizHawk. The importer stays the same.
6. `python -m tools.play_tas NAME` replays a run with no window, writes the logs, and says how far it got.
7. Check that the log reaches the last frame of the TAS. X1's log stopped 195 frames early for an unknown reason, and those frames had to be copied from the `.smv`.
8. A TAS ends at its last needed press. Add frames with no buttons for the credits, and any presses the last text boxes need. X1 needed eight taps of Start. List what was added in `movies/CREDITS.md`.
9. Save the console state at intervals, so parts of a run can be checked at the same time. X1's run takes about 35 minutes in one piece. One check from power-on to the credits is still needed at the end of Phases 2, 8 and 9.

Rules: download each file by hand from its TASVideos page, and keep the original in `build/`. The site's content is CC BY 2.0, so each converted movie in `movies/` is listed with its authors and link in `movies/CREDITS.md`. No ROM bytes go into a movie.

A TAS uses glitches and plays perfectly. It proves the whole game, but it does not cover normal play, so the short movies are still needed.

Exit: a committed log of addresses and states with no ROM bytes, movies that reach every stage, and at least one TAS that runs from power-on to the credits in our emulator with every `expect` passing.

### Phase 3: code coverage (done 2026-12-28)

1. Write `tools/match_x2.py`: compare each X2 routine with X3, ignoring addresses. It lists sure, possible and failed matches, and copies a name only for a sure and unique one.
2. RAM code at `$7E:2000`, the vectors, boot, scheduler and interrupts. Compare with X2's `boot_and_interrupts.md`.
3. Jump tables and code pointers, wave by wave: engine, player, Zero, objects, enemies, bosses, menus.
4. Search the high banks (`$39`, `$3A`, `$3C`, `$3D`, `$3F` first) for code the logs miss.

Exit: every logged instruction is traced. Raw jumps, raw table words, stops and conflicts are all 0.

Result (2026-12-28): done. 106,980 instructions are traced, 11.5% of the ROM. Stops, conflicts, raw jumps and raw table words are all 0.

Learned:

- `$02:F81E` is the one logged address left out. The game also enters `$02:F819` with a 16-bit A, which reads the same bytes as other instructions. `KNOWN_UNTRACED` in `tests/test_logged.py` holds it.
- `$02:D8A7` (find a free object slot) returns with 16-bit X and Y when no slot is free. Several callers then misread their next instruction: a bug in the original game that needs all slots full.
- `$01:ED81` to `$01:F0C4` holds whole objects that nothing points at. They are traced as unused code.
- `$04:FD5D` and `$3F:F19E` hold code from an older build. Its calls land in the middle of today's instructions, so it stays data.
- About 40% of X2's routines have a likely match in X3 (366 sure, 1,047 possible).

Moved to Phase 7: the written comparison with X2's `boot_and_interrupts.md`. The RAM code, scheduler and interrupts are traced.

### Phase 4: Cx4 (done 2026-12-29)

1. Declare the program with X2's `cx4_programs` hint. The tools came over in Phase 1.
2. Bring over X2's names. Find what the two changed bytes do.
3. Check each start address X3 writes to `$7F49-$7F4F` against X2's list.

Exit: no Cx4 program byte is `db`.

Result (2026-12-29): done. All 3,051 instructions are source, with 91 names from X2. The two changed bytes are the bank of the wireframe points: `$08`, not `$28`. Every job X3 starts is on X2's entry list. See `docs/systems/cx4.md`.

### Phase 5: typed data (done 2026-12-29)

1. Port `shift_build` and `play_shifted`. The pointer tools came over in Phase 1.
2. Graphics: point `unpack` at `$06:F732` and make the 218 streams assets.
3. Stage data: find X3's version of X2's layout, screen, block and collision tables, then unpack every stage.
4. Sprites, animation, palettes, hitboxes, spawn lists, text.
5. Banks `$09` to `$0B` and `$1A` to `$2C` end with no filler, so they cannot take a byte on their own. Move those by carrying the last byte into the next bank, as X1 did.

Exit: raw data refs are 0. A ROM with an extra byte in every bank that has room plays every movie the same.

Result (2026-12-29): done.

- Raw data refs went from 64 to 0.
- 63 of 64 banks move at once. All 26 short movies play the same. The TAS does too for its first 100,000 of 179,169 steps; the rest is not checked yet. Bank `$2C` cannot move: plain tiles fill it to its last byte.
- The 218 packed graphics streams are assets. All 17 stage layouts unpack exactly.
- The formats, and how a bank is moved, are in `docs/systems/data_formats.md`.
- An early TAS run stopped at step 68,197 and led to 20 missed pointers, all fixed.
- The full TAS on the shifted ROM waits for the final test in Phase 8.
- Only pointers used in a movie are proven. Still open: Vile's fights, the other ways to beat Bit and Byte, and the ride armours. Rerun `play_shifted` when movies of those exist.

### Phase 6: sound (done 2026-12-29)

1. Declare the uploads with X2's `sound` hint. The tools came over in Phase 1.
2. Read the upload table at `$09:8000`. Type every song, effect set and sample.

Exit: the driver is source and every track pointer is a label.

Result (2026-12-29): done. The driver and the shared samples are X2's, byte for byte, so X2's `sound` hint fits. All 84 uploads are source, with 0 raw sound words. Six jumps in the original go to a wrong address; two are labels plus an offset, and four can only be numbers. See `docs/systems/sound.md`. All 26 short movies still play the same with the banks moved. The movies compare pictures, not sound.

### Phase 7: names, files and notes

Result (2026-12-29): done. All 6,485 routines, 393 places in RAM and every data label have a name. The code is in 359 files by system and object (`config/layout.yaml`). `docs/systems/source_map.md` says which note covers which file. `tools.carry_names` paired X3 routines with X2's; each carried name was read again in X3's code. Pictures of every object that the TAS shows came from `tools.object_sheet --tas`, and the official enemy names from the cast text at `$39:EB16`.

1. RAM map and object structs first. Test X2's fields against X3's code before using them.
2. Names in this order: engine, player, Zero, weapons, objects, ride armours, enemies, bosses, menus, story scenes.
3. Render every object with `object_sheet`. Name from the picture and the official list.
4. Each wave moves its code into files with `config/layout.yaml` and writes its note.
5. Compare the boot, scheduler and interrupts with X2's `boot_and_interrupts.md`, and write X3's version.

Exit: 100% of routines and data labels named, one note per system.

### Phase 8: audit (done 2026-12-29)

1. A reader who did not write a note checks it against the code.
2. Replay every TAS run on the original and on the shifted ROM (`python -m tools.play_shifted --movies movies/tas_1923m.txt`, about 30 minutes). Fix what it finds.
3. Regenerate `docs/COVERAGE.md`. Close or log every open issue in `docs/OPEN_ISSUES.md`.

Exit: every "Done" line at the top holds, except the C port. The disassembly is complete here.

Result (2026-12-29): done. Fresh readers checked all 14 notes on the game against the code: about 1,800 statements, with some 180 corrections. The largest was the touch damage of all eight Mavericks. About 50 names changed, and 10 tasks in bank `$00` that only had local labels got names. The whole TAS (170,000 frames) and all 26 short movies play the same on the moved ROM. What is still open is in `docs/OPEN_ISSUES.md`.

### Phase 9: C port (done 2026-12-29)

A C port cannot match bytes. It is proved by playing in step with the ROM.

1. Port the harness, checker and window from X2.
2. Bring over X2's C for the sound driver and the Cx4 program, then for each routine `match_x2` calls sure. Each must still pass X3's checks.
3. Port the rest in the Phase 7 order, then the main loop and boot.
4. `mmx3.exe --verify` compares the C game with the ROM after every frame.

Rules: no inline assembly, no code that exists only to pass a check, and original bugs are kept only when the disassembly shows them, listed in `docs/systems/bugs.md`.

Exit: every routine is in C, and every TAS run matches the ROM on every frame.

Result (2026-12-29): done. 6,500 entry points are in C, along with the Cx4 program and the sound driver. The four left out are never called from C (`docs/systems/c_port.md`, "Known gaps"). The whole game in C matches the ROM on every frame of all 26 short movies and on all 179,169 steps of the TAS, from power-on to the credits. About 690 routines came from X2, some 5,700 were drafted from the disassembly by `tools/draft_port.py`, and the rest was written by hand. The TAS found four bugs that the short movies did not. What no check proves is in `docs/OPEN_ISSUES.md`.

### Phase 10: close the open issues (done 2026-12-30)

Result: every row of `docs/OPEN_ISSUES.md` has an answer or a reason why there is none.

- The 100% TAS 3241M was logged in BizHawk and replays from power-on to the last credits screen: all 175,075 steps match. It runs 6,174 instructions no real play had shown. The trace had them all already.
- `check_port` with 60 tries found one fault in the C: 14 video copies did not wait until they began. `start_dma` fixes it, and a test keeps it so.
- 20 scene movies play what no TAS does. They and the moved ROM found 10 plain-number pointers of Volt Kurageil, now labels.
- `tools.makers` shows which object types and states nothing makes.

Learned: a checker that plays the whole game can hide a fault that a check of single routines sees, and the other way round. Both are needed.

Every row of `docs/OPEN_ISSUES.md` ends as proved, proved unused, or cannot be known, with the reason.

1. C port: run `check_port` with 60 random tries. Explain every difference, or fix it. The checkers use only addresses and block lists that the game could use.
2. Scene movies: set up fights, bugs and never-run routines with `poke`, check them with `expect`, and run them through `play_port`.
3. Makers and starters: a tool that lists every place that makes an object or sets a player state, with the writes seen in play.
4. Pictures: look at every entry under "Looks not seen" and at the guessed names.
5. Leftovers: bank `$09` in the moved ROM, tile `$3C`, the X2 comparisons. Then the notes, the full gate and the TAS.

A scene set up with `poke` proves what the code does, not that play can get there. Its log never goes into `config/logged_code.txt`.

Exit: no row of `docs/OPEN_ISSUES.md` is without an answer or a reason why there is none.

## Open questions

- Are there cases where X3 reads a table that X2's tools expect at a fixed address?
- How many endings and Zero scenes are there? The code will tell.
