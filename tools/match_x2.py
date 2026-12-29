import argparse
import os
import sys
from typing import NamedTuple

from tools.rom import ROOT, fmt_addr, load_rom, parse_snes_addr, rom_path, snes_to_pc
from tools.trace import ENDS_PATH, call_targets, trace_project

X2_ROOT = os.path.join(ROOT, "..", "mega-man-x2-decomp")
X2_ROM_NAME = "Mega Man X2 (USA).sfc"
FEWEST_FIXED = 14
MOST_BYTES = 400
WINDOW = 40


class Match(NamedTuple):
    addr: int
    kind: str
    places: tuple


def masked(rom, pc, instr):
    raw = rom[pc : pc + instr.size]
    return (raw[0], *(raw[1:] if instr.size == 2 else (None,) * (instr.size - 1)))


def routine_at(cm, rom, entry, entries):
    pattern = []
    addr = entry
    while addr in cm.instrs and len(pattern) < MOST_BYTES and (addr == entry or addr not in entries):
        instr = cm.instrs[addr]
        pattern += masked(rom, snes_to_pc(addr), instr)
        addr += instr.size
        if instr.mnemonic in ENDS_PATH and addr not in cm.instrs:
            break
    return tuple(pattern)


def _longest_fixed(pattern):
    best = (0, 0)
    start = None
    for i, value in enumerate((*pattern, None)):
        if value is None:
            if start is not None and i - start > best[1] - best[0]:
                best = (start, i)
            start = None
        elif start is None:
            start = i
    return best


def find(rom, pattern):
    start, end = _longest_fixed(pattern)
    needle = bytes(pattern[start:end])
    fixed = [(i, value) for i, value in enumerate(pattern) if value is not None]
    places = []
    at = rom.find(needle)
    while at >= 0:
        first = at - start
        if first >= 0 and first + len(pattern) <= len(rom) and all(rom[first + i] == value for i, value in fixed):
            places.append(first)
        at = rom.find(needle, at + 1)
    return places


def to_snes(pc):
    return (pc >> 15) << 16 | 0x8000 | (pc & 0x7FFF)


def grade(addr, pattern, places):
    fixed = sum(value is not None for value in pattern)
    kind = "failed" if not places else "sure" if len(places) == 1 and fixed >= FEWEST_FIXED else "possible"
    return Match(addr, kind, tuple(map(to_snes, places)))


def _around(cm, addr, size):
    before = []
    at = addr
    ends = {a + instr.size: a for a, instr in ((a, cm.instrs[a]) for a in range(addr - size, addr) if a in cm.instrs)}
    while at in ends and len(before) < size:
        at = ends[at]
        before.append(at)
    after = []
    at = addr
    while at in cm.instrs and len(after) < size:
        after.append(at)
        at += cm.instrs[at].size
    return before[::-1], after


def counterpart(cm, x2_rom, x3_rom, addr):
    found = []
    for size in (2, 4, 8, 16, WINDOW):
        before, after = _around(cm, addr, size)
        places = []
        for run in (before + after, after, before):
            pattern = [value for a in run for value in masked(x2_rom, snes_to_pc(a), cm.instrs[a])]
            if len(pattern) - pattern.count(None) < 6:
                continue
            places = [to_snes(pc + addr - run[0]) for pc in find(x3_rom, pattern)]
            if places:
                break
        if len(places) == 1:
            return places
        found = places or found
    return found


def routines(cm):
    entries = set(cm.seeds)
    for instr in cm.instrs.values():
        if instr.mnemonic in ("JSR", "JSL"):
            entries |= set(call_targets(cm, instr))
    return {entry for entry in entries if entry in cm.instrs}


def match_all(cm, x2_rom, x3_rom):
    entries = routines(cm)
    for entry in sorted(entries):
        pattern = routine_at(cm, x2_rom, entry, entries)
        yield grade(entry, pattern, find(x3_rom, pattern))


def main(argv=None):
    parser = argparse.ArgumentParser(prog="match_x2")
    parser.add_argument("--x2", default=X2_ROOT)
    parser.add_argument("--at", nargs="*")
    parser.add_argument("--kind", choices=("sure", "possible", "failed"))
    options = parser.parse_args(argv)
    x2_rom = load_rom(os.environ.get("MMX2_ROM") or os.path.join(options.x2, X2_ROM_NAME))
    x3_rom = load_rom(rom_path())
    cm = trace_project(x2_rom, options.x2)
    if options.at:
        for text in options.at:
            places = counterpart(cm, x2_rom, x3_rom, parse_snes_addr(text))
            print(text, *map(fmt_addr, places))
        return 0
    counts = {}
    for match in match_all(cm, x2_rom, x3_rom):
        counts[match.kind] = counts.get(match.kind, 0) + 1
        if match.kind == options.kind:
            print(fmt_addr(match.addr), *map(fmt_addr, match.places))
    print(", ".join(f"{kind} {count}" for kind, count in sorted(counts.items())))
    return 0


if __name__ == "__main__":
    sys.exit(main())
