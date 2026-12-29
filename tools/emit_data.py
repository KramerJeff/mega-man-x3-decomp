from bisect import bisect_left
from dataclasses import dataclass

from tools.ram_code import RamBlocks
from tools.rom import canonical, pc_or_none

ABSOLUTE_JUMPS = (0x20, 0x4C)
LONG_JUMPS = (0x22, 0x5C)
PUSH_ABSOLUTE = 0xF4
ABSOLUTE_DATA_MODES = ("absolute", "absolute_x", "absolute_y")
LONG_DATA_MODES = ("long", "long_x")
WRAM_BANKS = (0x7E, 0x7F)
MIRROR_BANKS = (0x40, 0x70)
@dataclass
class DataUse:
    table: int
    count: int
    bank: int
    long: bool = False
    stride: int = 2


def split_mirror(operand):
    target = canonical(operand)
    mirror = operand & 0x800000
    if MIRROR_BANKS[0] <= target >> 16 < MIRROR_BANKS[1]:
        target -= 0x400000
        mirror |= 0x400000
    return target, mirror


def data_target(rom, instr, db):
    if instr.opcode in ABSOLUTE_JUMPS or instr.opcode in LONG_JUMPS:
        return None
    if instr.mode in ABSOLUTE_DATA_MODES and instr.opcode != PUSH_ABSOLUTE:
        if instr.operand < 0x8000:
            return None
        if db is None:
            return "raw"
        if db in WRAM_BANKS:
            return None
        target = ((db & 0x7F) << 16) | instr.operand
        return (target, 0) if pc_or_none(rom, target) is not None else "raw"
    if instr.mode in LONG_DATA_MODES:
        target, mirror = split_mirror(instr.operand)
        if (target >> 16) in WRAM_BANKS or (target & 0xFFFF) < 0x8000:
            return None
        return (target, mirror) if pc_or_none(rom, target) is not None else "raw"
    return None


def indirect_target(rom, instr, tables, blocks=RamBlocks()):
    target = blocks.to_rom((blocks.to_run(instr.addr) & 0xFF0000) | instr.operand)
    if target & 0xFFFF < 0x8000:
        return None
    if target in tables and pc_or_none(rom, target) is not None:
        return (target, 0)
    return "raw"


def _start_before(starts, at):
    found = bisect_left(starts, at)
    return starts[found - 1] if found else None


def plan_data(rom, cm, placed, tables, wanted, written, assets=()):
    asset_starts = sorted(a.start for a in assets)
    asset_ends = {a.start: a.end for a in assets}
    table_cover = {}
    for at, (use, sz, _, _) in tables.items.items():
        for b in range(at, at + sz):
            table_cover[b] = at
    plan = {}
    targets = set()
    direct_targets = set()
    raw_sites = []
    raw_indirect = []
    for instr in (i for group in placed.by_bank.values() for i in group):
        indirect = instr.mode == "absolute_x_indirect"
        if indirect:
            found = indirect_target(rom, instr, cm.tables, cm.ram_blocks)
        else:
            found = data_target(rom, instr, cm.data_bank.get(instr.addr))
        if found is None:
            continue
        sites = raw_indirect if indirect else raw_sites
        if found == "raw":
            sites.append(instr.addr)
            continue
        target, mirror = found
        if not indirect and cm.ram_blocks.block_at(target):
            plan[instr.addr] = (target, None, mirror)
        elif target in placed.starts:
            wanted.add(target)
            plan[instr.addr] = (target, None, mirror)
        elif target in placed.covered:
            start = placed.covered[target]
            wanted.add(start)
            plan[instr.addr] = (target, start, mirror)
        elif table_cover.get(target, target) != target:
            use = tables.items[table_cover[target]][0]
            if indirect:
                sites.append(instr.addr)
                continue
            targets.add(use.table)
            if isinstance(use, DataUse):
                direct_targets.add(use.table)
            plan[instr.addr] = (target, use.table, mirror)
        elif target - 1 in cm.offset_words:
            targets.add(target - 1)
            direct_targets.add(target - 1)
            plan[instr.addr] = (target, target - 1, mirror)
        elif (start := _start_before(asset_starts, target)) is not None and target < asset_ends[start]:
            targets.add(start)
            direct_targets.add(start)
            plan[instr.addr] = (target, start, mirror)
        else:
            targets.add(target)
            if not indirect:
                direct_targets.add(target)
            plan[instr.addr] = (target, None, mirror)
    written.raw_data_refs = len(raw_sites)
    written.raw_indirect = len(raw_indirect)
    written.raw_data_ref_sites = tuple(sorted(raw_sites))
    return plan, targets, targets - direct_targets


def data_label_names(symbols, targets, indirect_only, planned=None):
    names = {}
    for t in targets:
        prefix = "jtbl" if t in indirect_only else "data"
        names[t] = symbols.name_for(t) or (planned or {}).get(t) or f"{prefix}_{t:06X}"
    return names


def plan_data_pointers(rom, cm, placed, tables, assets, wanted):
    entry_cover = {}
    for at, (_, sz, _, _) in tables.items.items():
        for b in range(at, at + sz):
            entry_cover[b] = at
    sites = {}
    for addr, target in cm.data_pointer_sites.items():
        sites[addr] = (target, "lo")
    for addr, (target, part) in cm.data_pointer_pair_sites.items():
        sites[addr] = (target, part)
    for addr, (target, part) in cm.data_pointer_half_sites.items():
        sites[addr] = (target, f"{part}_byte")
    plan = {}
    labels = set()
    for addr in sorted(sites):
        if addr not in placed.starts:
            continue
        target, part = sites[addr]
        if target in placed.starts:
            wanted.add(target)
            plan[addr] = (target, 0, part)
            continue
        if target in placed.covered:
            raise ValueError(f"data pointer at ${addr:06X}: target ${target:06X} is inside an instruction")
        if (target & 0xFFFF) < 0x8000 or pc_or_none(rom, target) is None:
            raise ValueError(f"data pointer at ${addr:06X}: target ${target:06X} is not in the ROM")
        anchor = target
        asset = next((a for a in assets if a.start < target < a.end), None)
        if asset is not None:
            anchor = asset.start
        elif target in entry_cover:
            anchor = entry_cover[target]
        labels.add(anchor)
        plan[addr] = (anchor, target - anchor, part)
    return plan, labels
