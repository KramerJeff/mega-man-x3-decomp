import argparse
import sys
from collections import Counter
from dataclasses import dataclass, field
from pathlib import Path

from tools.rom import canonical, fmt_addr, load_rom, rom_path, snes_to_pc

PATH = Path(__file__).resolve().parent.parent / "config" / "logged_pointers.txt"
FARTHEST = 0x3000
LONGEST_STRIDE = 32
SHORTEST_RUN = 3


@dataclass
class LoggedPointers:
    words: dict = field(default_factory=dict)
    longs: set = field(default_factory=set)
    loads: dict = field(default_factory=dict)
    halves: dict = field(default_factory=dict)
    left_out: int = field(default=0, compare=False)


def _add(sites, site, bank):
    if sites.setdefault(site, bank) != bank:
        at = site if isinstance(site, int) else site[0]
        raise ValueError(f"pointer at {fmt_addr(at)} is used with banks ${sites[site]:02X} and ${bank:02X}")


def _distance(rom, low, high, target):
    value = rom[snes_to_pc(low)] | rom[snes_to_pc(high)] << 8
    distance = (target & 0xFFFF) - value
    return distance if value >= 0x8000 and 0 <= distance < FARTHEST else None


def _nearest(rom, pointer, pairs):
    near = [(d, low, high) for low, high in pairs if (d := _distance(rom, low, high, pointer.target)) is not None]
    return min(near)[1:] if near else None


def find_pointers(rom, pointers, code):
    found = LoggedPointers()
    loaded = {}
    owner = {start + i: start for start, size in code.items() for i in range(size)}
    for pointer in sorted(pointers):
        bank = pointer.target >> 16 & 0x7F
        word = _nearest(rom, pointer, [(low, low + 1) for low in pointer.low if low + 1 in pointer.high])
        if word is not None:
            site = word[0]
            if site in owner:
                loaded.setdefault(owner[site], []).append(bank)
            elif site + 2 in pointer.bank:
                found.longs.add(site)
            else:
                _add(found.words, site, bank)
            continue
        pairs = [(low, high) for low in pointer.low for high in pointer.high if low in owner and high in owner]
        half = _nearest(rom, pointer, pairs) if len(pairs) == 1 else None
        if half is None:
            found.left_out += 1
        else:
            _add(found.halves, (owner[half[0]], owner[half[1]]), bank)
    found.words = {site: bank for site, bank in found.words.items() if site not in found.longs}
    found.loads = {site: banks[0] for site, banks in loaded.items() if len(set(banks)) == 1}
    found.left_out += sum(len(banks) for banks in loaded.values() if len(set(banks)) > 1)
    return found


def merge(first, second):
    merged = LoggedPointers(dict(first.words), first.longs | second.longs, dict(first.loads), dict(first.halves))
    merged.left_out = first.left_out + second.left_out
    for mine, theirs in ((merged.words, second.words), (merged.loads, second.loads), (merged.halves, second.halves)):
        for site, bank in theirs.items():
            _add(mine, site, bank)
    merged.words = {site: bank for site, bank in merged.words.items() if site not in merged.longs}
    return merged


def _runs(sites):
    sites = sorted(sites)
    at = 0
    while at < len(sites):
        end = at + 1
        stride = sites[end] - sites[at] if end < len(sites) else 0
        while end < len(sites) and sites[end] - sites[end - 1] == stride <= LONGEST_STRIDE:
            end += 1
        count = end - at if end - at >= SHORTEST_RUN else 1
        yield sites[at], count, stride if count > 1 else 0
        at += count


def save_pointers(path, pointers):
    lines = []
    for bank in sorted(set(pointers.words.values())):
        for site, count, stride in _runs(s for s, b in pointers.words.items() if b == bank):
            lines.append(f"word {site:06X} {bank:02X} {count} {stride}")
    lines += [f"long {site:06X} {count} {stride}" for site, count, stride in _runs(pointers.longs)]
    lines += [f"load {site:06X} {bank:02X}" for site, bank in sorted(pointers.loads.items())]
    lines += [f"half {low:06X} {high:06X} {bank:02X}" for (low, high), bank in sorted(pointers.halves.items())]
    Path(path).write_text("".join(line + "\n" for line in lines), encoding="ascii", newline="\n")


def load_pointers(path):
    pointers = LoggedPointers()
    for line in Path(path).read_text(encoding="ascii").splitlines():
        kind, *parts = line.split()
        site = int(parts[0], 16)
        if kind == "word":
            bank, count, stride = int(parts[1], 16), int(parts[2]), int(parts[3])
            pointers.words.update((site + stride * i, bank) for i in range(count))
        elif kind == "long":
            count, stride = int(parts[1]), int(parts[2])
            pointers.longs.update(site + stride * i for i in range(count))
        elif kind == "load":
            pointers.loads[site] = int(parts[1], 16)
        elif kind == "half":
            pointers.halves[site, int(parts[1], 16)] = int(parts[2], 16)
        else:
            raise ValueError(f"unknown line {line!r}")
    return pointers


def main(argv=None):
    from tools.facts import read_pointers
    from tools.rom import ROOT
    from tools.trace import trace_project

    parser = argparse.ArgumentParser(prog="logged_pointers")
    parser.add_argument("logs", nargs="+")
    options = parser.parse_args(argv)
    rom = load_rom(rom_path())
    code = {canonical(a): i.size for a, i in trace_project(rom, ROOT).placed_instrs().items()}
    used = set()
    for path in options.logs:
        used |= read_pointers(path)
    found = find_pointers(rom, used, code)
    if PATH.exists():
        found = merge(load_pointers(PATH), found)
    save_pointers(PATH, found)
    counts = Counter({"words": len(found.words), "longs": len(found.longs), "loads": len(found.loads), "halves": len(found.halves)})
    print(", ".join(f"{count} {name}" for name, count in counts.items()) + f", {found.left_out} left out")
    return 0


if __name__ == "__main__":
    sys.exit(main())
