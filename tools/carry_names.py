import argparse
import os
import sys
from typing import NamedTuple

from tools.match_x2 import FEWEST_FIXED, X2_ROM_NAME, X2_ROOT
from tools.name_queue import BRANCH_MODES, CALLS, RETURNS, TAIL_JUMPS, routine_starts
from tools.rom import canonical, load_rom, rom_path, ROOT, snes_to_pc
from tools.trace import INDIRECT_MODES, jump_target

DATA_MODES = {"absolute", "absolute_x", "absolute_y", "long", "long_x"}
MOST_STEPS = 3000
FEWEST_NEAR = 8
GRAM = 4
LONG_DISPATCHER = 40


class Shape(NamedTuple):
    steps: tuple
    at: tuple
    fixed: int


def shape_of(cm, rom, entry, starts):
    order = []
    place = {}
    work = [entry]
    while work and len(order) < MOST_STEPS:
        addr = work.pop()
        while addr in cm.instrs and addr not in place and (addr == entry or addr not in starts):
            place[addr] = len(order)
            order.append(addr)
            instr = cm.instrs[addr]
            following = addr + instr.size
            following += cm.inline_data.get(following, 0)
            if instr.mode in BRANCH_MODES or instr.mnemonic in ("JMP", "JML"):
                targets = [] if instr.mode in INDIRECT_MODES else [jump_target(instr)]
                work += [t for t in targets if t not in starts]
            if instr.mnemonic in RETURNS or instr.mnemonic in TAIL_JUMPS:
                break
            addr = following
    steps = []
    fixed = 0
    for addr in order:
        instr = cm.instrs[addr]
        if instr.size == 1:
            steps.append((instr.opcode,))
            fixed += 1
        elif instr.mode in BRANCH_MODES:
            steps.append((instr.opcode, place.get(jump_target(instr))))
            fixed += 2
        elif instr.size == 2:
            steps.append((instr.opcode, rom[snes_to_pc(addr) + 1]))
            fixed += 2
        else:
            steps.append((instr.opcode, None))
            fixed += 1
    return Shape(tuple(steps), tuple(order), fixed)


def shapes(game):
    cm, rom = game
    starts = routine_starts(cm)
    return {a: shape_of(cm, rom, a, starts) for a in sorted(starts)}


def _by_steps(found):
    groups = {}
    for addr, shape in found.items():
        groups.setdefault(shape.steps, []).append(addr)
    return groups


def _targets(cm, addr):
    instr = cm.instrs[addr]
    if instr.mode in INDIRECT_MODES:
        return list(cm.indirect_targets.get(addr, ()))
    if instr.mnemonic in CALLS or instr.mnemonic in TAIL_JUMPS or instr.mode in BRANCH_MODES:
        return [jump_target(instr)]
    return []


def _between(old, new, pairs):
    old_list, new_list = sorted(old), sorted(new)
    old_at = {a: i for i, a in enumerate(old_list)}
    new_at = {a: i for i, a in enumerate(new_list)}
    for step in (1, -1):
        for a, b in sorted(pairs.items(), reverse=step < 0):
            i, j = old_at[a] + step, new_at[b] + step
            while 0 <= i < len(old_list) and 0 <= j < len(new_list):
                a2, b2 = old_list[i], new_list[j]
                if old[a2].steps != new[b2].steps or a2 in pairs:
                    break
                yield a2, b2
                i, j = i + step, j + step


def pair_routines(old_game, new_game, near=None):
    old, new = shapes(old_game), shapes(new_game)
    pairs = {}
    taken = {}

    def add(a, b, loose=False):
        if a not in old or b not in new or not loose and old[a].steps != new[b].steps:
            return False
        if pairs.get(a, b) != b or taken.get(b, a) != a:
            return False
        fresh = a not in pairs
        pairs[a] = b
        taken[b] = a
        return fresh

    new_groups = _by_steps(new)
    for steps, places in _by_steps(old).items():
        others = new_groups.get(steps, [])
        if len(places) == len(others) == 1 and old[places[0]].fixed >= FEWEST_FIXED:
            add(places[0], others[0])
    for a, b in (near or {}).items():
        add(a, b, True)

    def through_calls(work):
        while work:
            a = work.pop()
            for i, j in zip(old[a].at, new[pairs[a]].at):
                first, second = _targets(old_game[0], i), _targets(new_game[0], j)
                if len(first) == len(second):
                    work += [x for x, y in zip(first, second) if add(x, y)]

    through_calls(list(pairs))
    while True:
        fresh = [a for a, b in list(_between(old, new, pairs)) if add(a, b)]
        if not fresh:
            return pairs
        through_calls(fresh)


def without_bare_dispatchers(old_game, new_game, pairs):
    old_shapes = shapes(old_game)
    old_cm = old_game[0]
    kept = {}
    for a, b in pairs.items():
        states = {t for at in old_shapes[a].at if at in old_cm.indirect_targets for t in old_cm.indirect_targets[at]}
        if states and old_shapes[a].fixed < LONG_DISPATCHER and 2 * sum(t in pairs for t in states) < len(states):
            continue
        kept[a] = b
    return kept


def _opcodes(shape):
    return tuple(step[0] for step in shape.steps)


def pair_near(old_game, new_game):
    old, new = shapes(old_game), shapes(new_game)
    near = {}
    while True:
        pairs = pair_routines(old_game, new_game, near)
        taken = set(pairs.values())
        groups = [{}, {}]
        for group, found, done in ((groups[0], old, pairs), (groups[1], new, taken)):
            for addr, shape in found.items():
                if addr not in done and len(shape.steps) >= FEWEST_NEAR:
                    group.setdefault(_opcodes(shape), []).append(addr)
        fresh = {
            places[0]: groups[1][key][0]
            for key, places in groups[0].items()
            if len(places) == 1 and len(groups[1].get(key, ())) == 1
        }
        if not fresh:
            return {a: b for a, b in pairs.items() if old[a].steps == new[b].steps}, {
                a: b for a, b in pairs.items() if old[a].steps != new[b].steps
            }
        near.update(fresh)


def _grams(shape):
    codes = _opcodes(shape)
    return {codes[i : i + GRAM] for i in range(max(1, len(codes) - GRAM + 1))}


def alike(old_game, new_game, pairs):
    old = {a: _grams(s) for a, s in shapes(old_game).items() if a not in pairs}
    taken = set(pairs.values())
    owners = {}
    for a, grams in old.items():
        for gram in grams:
            owners.setdefault(gram, []).append(a)
    found = {}
    for b, shape in shapes(new_game).items():
        if b in taken or len(shape.steps) < FEWEST_NEAR:
            continue
        grams = _grams(shape)
        shared = {}
        for gram in grams:
            for a in owners.get(gram, ()):
                shared[a] = shared.get(a, 0) + 1
        if shared:
            score, a = max((n / len(grams | old[a]), -a) for a, n in shared.items())
            found[b] = (-a, score)
    return found


def _data_address(cm, instr):
    if instr.mode not in DATA_MODES or instr.mnemonic in CALLS or instr.mnemonic in TAIL_JUMPS:
        return None
    if instr.size == 4:
        return canonical(instr.operand) if instr.operand & 0x8000 and instr.operand >> 16 < 0x7E else instr.operand
    if instr.operand < 0x2000:
        return 0x7E0000 | instr.operand
    if instr.operand < 0x8000:
        return None
    bank = cm.data_bank.get(instr.addr)
    if bank is None:
        return None
    where = bank << 16 | instr.operand
    return where if bank in (0x7E, 0x7F) else canonical(where)


def votes(old_game, new_game, pairs):
    found = {}
    old_starts, new_starts = routine_starts(old_game[0]), routine_starts(new_game[0])
    for a, b in pairs.items():
        first = shape_of(*old_game, a, old_starts)
        second = shape_of(*new_game, b, new_starts)
        for i, j in zip(first.at, second.at):
            x = _data_address(old_game[0], old_game[0].instrs[i])
            y = _data_address(new_game[0], new_game[0].instrs[j])
            if x is not None and y is not None:
                counts = found.setdefault(x, {})
                counts[y] = counts.get(y, 0) + 1
    return found


def _best(counts):
    ordered = sorted(counts.items(), key=lambda item: -item[1])
    if len(ordered) > 1 and ordered[0][1] == ordered[1][1]:
        return None
    return ordered[0][0]


def both_ways(found):
    back = {}
    for a, counts in found.items():
        for b, count in counts.items():
            back.setdefault(b, {})[a] = count
    result = {}
    for a, counts in found.items():
        b = _best(counts)
        if b is not None and _best(back[b]) == a:
            result[a] = b
    return result


def load_games(x2=X2_ROOT):
    from tools.trace import trace_project

    x2_rom = load_rom(os.environ.get("MMX2_ROM") or os.path.join(x2, X2_ROM_NAME))
    x3_rom = load_rom(rom_path())
    return (trace_project(x2_rom, x2), x2_rom), (trace_project(x3_rom, ROOT), x3_rom)


def main(argv=None):
    from tools.symbols import load_symbols

    parser = argparse.ArgumentParser(prog="carry_names")
    parser.add_argument("--x2", default=X2_ROOT)
    parser.add_argument("--kind", choices=("same", "near", "alike", "ram"), default="same")
    options = parser.parse_args(argv)
    old_game, new_game = load_games(options.x2)
    old_names = load_symbols(os.path.join(options.x2, "symbols"))
    new_names = load_symbols(os.path.join(ROOT, "symbols"))
    same, near = pair_near(old_game, new_game)
    both = {**same, **near}
    if options.kind == "ram":
        for a, b in sorted(both_ways(votes(old_game, new_game, both)).items()):
            if a >> 16 >= 0x7E and old_names.name_for(a):
                print(old_names.name_for(a), f"${a >> 16:02X}:{a & 0xFFFF:04X} ${b >> 16:02X}:{b & 0xFFFF:04X}")
        return 0
    if options.kind == "alike":
        for b, (a, score) in sorted(alike(old_game, new_game, both).items()):
            if old_names.name_for(a):
                print(f"code_{b:06X} {old_names.name_for(a)} {score:.2f}")
        return 0
    kept = without_bare_dispatchers(old_game, new_game, both)
    for a, b in sorted(kept.items(), key=lambda pair: pair[1]):
        if a in (same if options.kind == "same" else near) and old_names.name_for(a) and not new_names.name_for(b):
            print(f"code_{b:06X}={old_names.name_for(a)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
