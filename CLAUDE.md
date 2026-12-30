# Mega Man X3 decompilation

## Goal
Turn Mega Man X3 (USA) (sha1 b226f7ec59283b05c1e276e2f433893f45027cac) into a byte-matching, named, documented asar disassembly, then a behavioural C port.

The plan is `docs/ROADMAP.md`. Read it before starting a phase.

## Status
Phases 0 to 10 are done: the ROM rebuilds, two whole TAS runs replay in our emulator, all code the logs saw is traced (106,975 instructions, no stops or conflicts), the Cx4 program is source, and data pointers are labels, so the banks can move, the sound driver and data are source, every routine is named, filed and covered by a note, and every note was checked by a second reader. The whole game also runs in C (`port/`) and matches the ROM on every frame of the short movies and both TAS runs. What is not proved is in `docs/OPEN_ISSUES.md`.

## Environment
- Python: `C:\Users\jeffk\AppData\Local\Programs\Python\Python312\python.exe` (call by full path; `python` on PATH is a Store stub).
- clang: `C:\Program Files\LLVM\bin\clang.exe`.
- asar 1.91: copy `asar.exe` from `../mega-man-x2-decomp/tools/bin/` to `tools/bin/`.
- LakeSnes source: copy `../mega-man-x2-decomp/build/lakesnes_src/` to `build/lakesnes_src/`.
- ROM: the `.sfc` in the repo root, or the path in env `MMX3_ROM`.
- X2 decomp, the source of the tools: `../mega-man-x2-decomp`. X1: `../mega-man-x-decomp`.

## Gate
Run `python -m pytest`, then `python tools/check_build.py`, which must print `MATCH b226f7ec59283b05c1e276e2f433893f45027cac`. A bad or unused hint fails it.

## Commands
- `python -m pytest -m "not real_rom"`: fast loop without the ROM. `-n 0` runs serially.
- `python tools/check_build.py [--no-emit]`: `--no-emit` assembles `asm/` as it is.
- `python -m tools.trace`: size of the trace, stops and conflicts.
- `python -m tools.validate_hints [--redundant]`: checks every hint; prints nothing when clean.
- `python -m tools.suggest [--bank $BB] [--limit N]`: likely code pointers and tables.
- `python -m tools.match_x2 [--kind sure|possible|failed] [--at $BB:AAAA]`: X2 routines that also exist in X3.
- `python -m tools.carry_names --kind same|near|alike|ram`: X2 names for X3 routines of the same shape. A proposal: read the X3 code first.
- `python -m tools.object_sheet [--tas] [--spawns]`: a picture of each object type in `build/objects/` (`--tas` takes about 28 minutes).
- `python -m tools.unused_code`: code nothing reaches, as hints to paste. Check that its calls land on real instructions first.
- `python -m tools.name_queue [--bank $BB] [--limit N]`: unnamed routines, most called first.
- `python -m tools.rename_symbols old=new [--dry-run]`: the only way to rename a symbol.
- `python -m tools.symbols export`: Mesen and bsnes label files in `build/`.
- `python -m tools.report`: regenerates `docs/COVERAGE.md`.
- `python -m tools.play movies/*.txt`: plays short movies and writes their logs to `build/facts/`.
- `python -m tools.play_tas NAME [--parts]`: replays a TAS; `--parts` checks it in parallel from saved states (`docs/TAS.md`).
- `python -m tools.logged build/facts/*.log`: merges logs into `config/logged_code.txt`.
- `python -m tools.logged_pointers build/facts/*.log`: the same for pointers, into `config/logged_pointers.txt`.
- `python -m tools.play_shifted [BANK[:LABEL] ...] [--each] [--movies ...]`: adds a byte to banks, replays movies and compares every frame. No bank means all of them; no movie means all but the TAS (about 4 minutes; the TAS takes about 30). Run it after changing pointer hints.
- `python -m tools.shift_build [BANK ...|--all]`: only builds that ROM.
- `python -m tools.unpack`: the packed graphics as lines for `config/assets.yaml`.
- `python -m tools.stages [N ...] [--kit] [--seconds S]`: plays stages at random and keeps the best movie.
- `python -m tools.scenes [NAMES] [--jobs N]`: records `movies/scene_NAME.txt` from `config/scenes.yaml`. The scenes set RAM, so their logs never go into `config/logged_code.txt`.
- `python -m tools.makers [--field HEX]`: every place that makes an object or sets a state, with every number it can write.
- `python -m tools.progress`: named, documented and ported routine counts.
- `python -m tools.draft_port NAME ... [--write]`: writes readable C for a routine from its assembly (`docs/systems/drafter.md`).
- `python -m tools.check_port [FILES ...] [--movies NAME ...]`: runs C routines beside the original ones, in movies and random states.
- `python -m tools.port_chip [FILES ...]`: the same for the Cx4 program. `python -m tools.port_sound`: the same for the sound driver.
- `python -m tools.play_port [--movies NAME ...]`: the whole game in C beside the ROM, compared every frame. About 10 minutes for the short movies and 45 for a TAS.
- `python -m tools.play_port --build`: makes `build/port/play/mmx3.exe`; run it with the ROM's path (`--verify` compares it with the ROM).

## Layout
- `docs/systems/`: one note per system. `source_map.md` says which note covers which folder of `asm/`.
- `config/layout.yaml`: which routines go in which file. `config/structs.yaml`: object fields.
- `symbols/rom.txt`, `symbols/ram.txt`: one `name = $BB:AAAA ; 0xSIZE` per line. Data without a name there is named after its reader.
- `port/`: the game in C. `src/` mirrors `asm/`, `cx4/` and `sound/` are the two other programs, the rest checks or plays it. See `docs/systems/c_port.md`; how to add a routine: `docs/systems/porting_guide.md`.
- `asm/`, `assets/`, `build/`: generated, ignored by git.

## Rules
- The ROM, and any file holding bytes copied from it (`assets/`, generated `asm/`), is never committed.
- Every commit keeps the gate passing.
- Never work on `main`; one branch per feature. All git work is done by a Sonnet agent.
- Test-driven: every tool gets its failing test first.
- No code comments in source or tools. Explanations go in `docs/`.
- At most 3 subagents at once.
- An X2 name, hint or C routine comes over only when `tools.match_x2` shows the code is the same. Everything else is found from X3.
- A note in `docs/systems/` is written only after reading every state of the routine it describes.
- Names are `snake_case` for routines and RAM, `UPPER_SNAKE` for constants. Renames go through `tools.rename_symbols`.
- Third-party recomp code (PolyForm Noncommercial) is for reading only. Never copy its code or data files.
