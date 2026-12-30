import argparse
import sys
from bisect import bisect_right
from collections import defaultdict
from pathlib import Path

from tools.object_sheet import LISTS
from tools.trace import call_targets, successors

STORES = {"STA": ("a", "b"), "STX": ("x", "xh"), "STY": ("y", "yh"), "STZ": ("0", "0")}
FIELD_MODES = {"absolute_x", "absolute_y", "direct"}
PLACE_MODES = {"absolute", "absolute_x", "absolute_y"}
MOVES = {"TXA": ("a", "x"), "TYA": ("a", "y"), "TAX": ("x", "a"), "TAY": ("y", "a"), "TXY": ("y", "x"), "TYX": ("x", "y")}
HIGH = {"a": "b", "x": "xh", "y": "yh"}
LOW = {high: low for low, high in HIGH.items()}
LOADS = {"LDA": "a", "LDX": "x", "LDY": "y", "PLA": "a", "PLX": "x", "PLY": "y"}
CHANGES_A = {"ADC", "SBC", "AND", "ORA", "EOR", "TDC", "TSC"}
ON_A = {"ASL", "LSR", "ROL", "ROR"}
STEPS = {"INC": ("a", 1), "DEC": ("a", -1), "INX": ("x", 1), "DEX": ("x", -1), "INY": ("y", 1), "DEY": ("y", -1)}
CALLS = {"JSR", "JSL"}
BYTE = 0xFF
SMALL_OBJECTS = {"small_objects": (0x1D18, 0x10, 16)}
ALL_LISTS = LISTS | SMALL_OBJECTS | {"vehicle": (0x0CC8, 0x50, 1)}
TYPE = 0x0A
FINDERS = {
    "find_item_slot": "items",
    "find_effect_slot": "effects",
    "find_shot_effect_slot": "shot_effects",
    "find_small_object_slot": "small_objects",
    "find_enemy_slot": "enemies",
    "find_shot_slot": "shots",
    "find_enemy_shot_slot": "enemy_shots",
}


def _is_field(base, field, lists):
    if base == field:
        return True
    return any(start <= base < start + size * count and (base - start) % size == field for start, size, count in lists.values())


def byte_stores(cm, field, lists):
    for at, instr in sorted(cm.instrs.items()):
        regs = STORES.get(instr.mnemonic)
        if regs is None or instr.mode not in FIELD_MODES | PLACE_MODES:
            continue
        m8, x8 = cm.flags[at]
        is_byte = x8 if instr.mnemonic in ("STX", "STY") else m8
        known = lists if instr.mode in PLACE_MODES else {}
        for reg, base in zip(regs, (instr.operand, instr.operand + 1)):
            if reg == regs[0] or not is_byte:
                if _is_field(base, field, known) and not (instr.mode == "absolute" and base == field):
                    yield at, reg


class Values:
    def __init__(self, cm):
        self.cm = cm
        self.before = defaultdict(list)
        self.changes = {}
        for at, instr in cm.instrs.items():
            for target, is_call in successors(cm, instr):
                self.before[target].append((at, is_call))

    def find(self, at, reg):
        numbers, places, seen = set(), set(), set()
        work = [(at, reg, 0)]
        while work:
            here = work.pop()
            if here in seen:
                continue
            seen.add(here)
            spot, reg, step = here
            if reg == "0":
                numbers.add(step & BYTE)
                continue
            sources = self.before[spot]
            if not sources:
                places.add(spot)
            for source, is_call in sources:
                work.extend(self._back(source, is_call, reg, step, numbers, places))
        return numbers, places

    def _back(self, at, is_call, reg, step, numbers, places):
        instr = self.cm.instrs[at]
        if instr.mnemonic in CALLS and not is_call and self._changed(at, reg):
            places.add(at)
            return []
        found = self._undo(at, reg)
        if found is None:
            places.add(at)
            return []
        kind, value = found
        if kind == "number":
            numbers.add((value + step) & BYTE)
            return []
        next_reg, change = value
        step += change
        if abs(step) > BYTE:
            places.add(at)
            return []
        return [(at, next_reg, step)]

    def _undo(self, at, reg):
        instr = self.cm.instrs[at]
        m8, x8 = self.cm.flags[at]
        name, low = instr.mnemonic, LOW.get(reg, reg)
        is_high = reg != low
        is_byte = m8 if low == "a" else x8
        same = "reg", (reg, 0)
        if name == "XBA" and low == "a":
            return "reg", (HIGH["a"] if reg == "a" else "a", 0)
        if name in ("SEP", "REP") and is_high and low != "a":
            return ("number", 0) if x8 else same
        if LOADS.get(name) == low:
            if is_high and is_byte:
                return same if low == "a" else ("number", 0)
            if instr.mode.startswith("immediate"):
                return "number", instr.operand >> 8 if is_high else instr.operand & BYTE
            return None
        if name in MOVES and MOVES[name][0] == low:
            source = MOVES[name][1]
            if is_high and is_byte:
                return same if low == "a" else ("number", 0)
            return "reg", (HIGH[source] if is_high else source, 0)
        if name in STEPS and STEPS[name][0] == low and (low != "a" or instr.mode == "accumulator"):
            if is_high:
                return same if is_byte else None
            return "reg", (reg, STEPS[name][1])
        if low == "a" and (name in CHANGES_A or name in ON_A and instr.mode == "accumulator"):
            return same if is_high and is_byte and name not in ("TDC", "TSC") else None
        if name in ("MVN", "MVP") or low == "x" and name == "TSX":
            return None
        return same

    def _changed(self, at, reg):
        return any(self._changes(target, reg) for target in call_targets(self.cm, self.cm.instrs[at])) or not call_targets(self.cm, self.cm.instrs[at])

    def _changes(self, start, reg):
        key = start, reg
        if key not in self.changes:
            seen, work = set(), [start]
            self.changes[key] = False
            while work:
                at = work.pop()
                if at in seen:
                    continue
                seen.add(at)
                if at not in self.cm.instrs or self._undo(at, reg) != ("reg", (reg, 0)):
                    self.changes[key] = True
                    break
                work.extend(target for target, _ in successors(self.cm, self.cm.instrs[at]))
        return self.changes[key]


def list_of(cm, values, at, finders, lists):
    instr = cm.instrs[at]
    if instr.mode == "direct":
        return {"self"}
    for name, (start, size, count) in lists.items():
        if start <= instr.operand < start + size * count:
            return {name}
    numbers, places = values.find(at, "x" if instr.mode == "absolute_x" else "y")
    found = {finders.get(target, "?") for place in places for target in (call_targets(cm, cm.instrs[place]) if cm.instrs[place].mnemonic in CALLS else [None])}
    return found | ({"?"} if numbers else set())


def find_makers(cm, finders, lists, field=TYPE):
    values = Values(cm)
    for at, reg in byte_stores(cm, field, lists):
        numbers, places = values.find(at, reg)
        yield at, list_of(cm, values, at, finders, lists), numbers, places


def format_makers(makers, names):
    starts = sorted(names)

    def place(at):
        start = starts[bisect_right(starts, at) - 1]
        return f"{names[start]}+{at - start:X}"

    made = defaultdict(set)
    for at, lists, numbers, places in makers:
        for name in lists:
            for number in numbers:
                made[name, f"{number:02X}"].add(place(at))
            if places:
                made[name, "??"].add(f"{place(at)} from {' '.join(sorted(map(place, places)))}")
    return [f"{name} {number} {', '.join(sorted(found))}" for (name, number), found in sorted(made.items())]


def main(argv=None):
    from tools.rom import ROOT, load_rom, rom_path
    from tools.symbols import load_symbols
    from tools.trace import trace_project

    parser = argparse.ArgumentParser(prog="makers")
    parser.add_argument("--field", type=lambda text: int(text, 16), default=TYPE)
    options = parser.parse_args(argv)
    cm = trace_project(load_rom(rom_path()), ROOT)
    names = {at: name for at, name in load_symbols(str(Path(ROOT) / "symbols")).rom.items() if at in cm.instrs}
    finders = {at: FINDERS[name.removesuffix("_long")] for at, name in names.items() if name.removesuffix("_long") in FINDERS}
    print("\n".join(format_makers(find_makers(cm, finders, ALL_LISTS, options.field), names)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
