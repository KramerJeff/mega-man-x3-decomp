# Mega Man X3 decompilation

## Goal
Turn Mega Man X3 (USA) (sha1 b226f7ec59283b05c1e276e2f433893f45027cac) into a byte-matching, named, documented asar disassembly, then a behavioural C port.

The plan is `docs/ROADMAP.md`. Read it before starting a phase.

## Status
Phase 0. No tools exist yet. Next is Phase 1.

## Environment
- Python: `C:\Users\jeffk\AppData\Local\Programs\Python\Python312\python.exe` (call by full path; `python` on PATH is a Store stub).
- clang: `C:\Program Files\LLVM\bin\clang.exe`.
- asar 1.91: copy `asar.exe` from `../mega-man-x2-decomp/tools/bin/` to `tools/bin/`.
- LakeSnes source: copy `../mega-man-x2-decomp/build/lakesnes_src/` to `build/lakesnes_src/`.
- ROM: the `.sfc` in the repo root, or the path in env `MMX3_ROM`.
- X2 decomp, the source of the tools: `../mega-man-x2-decomp`. X1: `../mega-man-x-decomp`.

## Gate (from Phase 1)
Run `python -m pytest`, then `python tools/check_build.py`, which must print `MATCH b226f7ec59283b05c1e276e2f433893f45027cac`.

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
