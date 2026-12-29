from bisect import bisect_left, bisect_right
import os
from dataclasses import dataclass, field
from functools import cached_property

from tools import emit_cx4
from tools.cx4_decode import macro_lines
from tools.data_names import plan_data_names, stored_in
from tools.sound import SWAP, sound_lines
from tools.emit_data import (
    ABSOLUTE_DATA_MODES,
    ABSOLUTE_JUMPS,
    LONG_DATA_MODES,
    DataUse,
    LONG_JUMPS,
    data_label_names,
    plan_data,
    plan_data_pointers,
    split_mirror,
)
from tools.hardware import HARDWARE
from tools.layout import split_bank, write_lines
from tools.local_labels import LocalLabels, plan_local_labels
from tools.rom import canonical, fmt_addr, pc_or_none, snes_to_pc
from tools.symbols import is_ram_address

VECTORS_START = 0xFFE4
VECTORS_END = 0x10000
HEADER_AT = 0xFFC0

SUFFIX = {
    "direct": ".b",
    "direct_x": ".b",
    "direct_y": ".b",
    "direct_indirect": ".b",
    "direct_indirect_long": ".b",
    "direct_x_indirect": ".b",
    "direct_indirect_y": ".b",
    "direct_indirect_long_y": ".b",
    "stack_relative": ".b",
    "stack_relative_indirect_y": ".b",
    "absolute": ".w",
    "absolute_x": ".w",
    "absolute_y": ".w",
    "absolute_indirect": ".w",
    "absolute_indirect_long": ".w",
    "absolute_x_indirect": ".w",
    "long": ".l",
    "long_x": ".l",
}

OPERAND = {
    "direct": "${:02X}",
    "direct_x": "${:02X},x",
    "direct_y": "${:02X},y",
    "direct_indirect": "(${:02X})",
    "direct_indirect_long": "[${:02X}]",
    "direct_x_indirect": "(${:02X},x)",
    "direct_indirect_y": "(${:02X}),y",
    "direct_indirect_long_y": "[${:02X}],y",
    "stack_relative": "${:02X},s",
    "stack_relative_indirect_y": "(${:02X},s),y",
    "absolute": "${:04X}",
    "absolute_x": "${:04X},x",
    "absolute_y": "${:04X},y",
    "absolute_indirect": "(${:04X})",
    "absolute_indirect_long": "[${:04X}]",
    "absolute_x_indirect": "(${:04X},x)",
    "long": "${:06X}",
    "long_x": "${:06X},x",
    "relative": "${:06X}",
    "relative_long": "${:06X}",
}


class Emitted(list):
    def __init__(self, *args):
        super().__init__(*args)
        self.operand_plan = {}

    skipped = 0
    unplaced = 0
    raw_branches = 0
    raw_jumps = 0
    raw_table_words = 0
    tables_written = 0
    tables_skipped = 0
    code_pointers_labelled = 0
    code_pointer_halves_labelled = 0
    data_pointer_immediates = 0
    data_table_words = 0
    long_data_table_words = 0
    offset_words = 0
    raw_data_refs = 0
    raw_indirect = 0
    cx4_raw_words = 0
    raw_sound_words = 0
    data_labels = 0
    raw_data_ref_sites = ()
    ram_operands = 0
    hardware_operands = 0
    struct_operands = 0
    index_struct_operands = 0
    ram_defs = ()
    hardware_defs = ()
    struct_defs = ()
    mark_error = None
    mark = None
    mark_data = False


INDEX = {"absolute_x": ",x", "absolute_y": ",y", "long_x": ",x"}
DIRECT_MODES = (
    "direct",
    "direct_x",
    "direct_y",
    "direct_indirect",
    "direct_indirect_long",
    "direct_x_indirect",
    "direct_indirect_y",
    "direct_indirect_long_y",
)
OPERAND_MODES = ("absolute", "absolute_x", "absolute_y", "long", "long_x")
INDEXED_ABSOLUTE = ("absolute_x", "absolute_y")
PUSH_EFFECTIVE_ADDRESS = 0xF4
SYSTEM_BANKS = tuple(range(0x00, 0x40)) + tuple(range(0x80, 0xC0))
HARDWARE_BY_NAME = {name: address for address, name in HARDWARE.items()}


class RamNames:
    def __init__(self, sym):
        self.sym = sym
        self.starts = sorted(sym.ram)
        self.longest = max((sym.size_for(sym.ram[a]) or 1 for a in self.starts), default=1)

    def name(self, full):
        sym = self.sym
        i = bisect_right(self.starts, full) - 1
        while i >= 0 and full - self.starts[i] < self.longest:
            start = self.starts[i]
            name = sym.ram[start]
            if full - start < (sym.size_for(name) or 1):
                return (name, name) if start == full else (name, f"{name}+{full - start}")
            i -= 1
        return None


def ram_address(addr, db, mode):
    if mode in LONG_DATA_MODES:
        return addr if is_ram_address(addr) else None
    if mode not in OPERAND_MODES:
        return None
    if db is not None and 0x70 <= db <= 0x7D and addr < 0x8000:
        return (db << 16) | addr
    if addr < 0x2000:
        if mode in INDEXED_ABSOLUTE and addr < 0x0100:
            return None
        if db == 0x7F:
            return 0x7F0000 | addr
        if db is not None and (db in SYSTEM_BANKS or db == 0x7E):
            return 0x7E0000 | addr
        return None
    if db in (0x7E, 0x7F):
        return (db << 16) | addr
    return None


def ram_operand(ram, addr, db, mode):
    full = ram_address(addr, db, mode)
    return ram.name(full) if full is not None else None


INDEXED_BASE_MODES = ("absolute_x", "absolute_y", "long_x")


def indexed_base_operand(symbols, symbol, addr, db, mode):
    if mode not in INDEXED_BASE_MODES or symbols.ram.get(symbols.by_name.get(symbol)) != symbol:
        return None
    full = ram_address(addr, db, mode)
    if full is None:
        return None
    distance = full - symbols.addr_for(symbol)
    if abs(distance) > 0xFF:
        return None
    return symbol, f"{symbol}{distance:+d}" if distance else symbol


def direct_page_struct(structs, d):
    if isinstance(d, str):
        return structs.get(d)
    return next((s for s in structs.values() if s.base == d), None) if d else None


def struct_operand(structs, offset, d):
    struct = direct_page_struct(structs, d)
    found = struct.field_at(offset) if struct is not None else None
    if found is None:
        return None
    name, inner = found
    return name, f"{name}+{inner}" if inner else name


INDEX_REGISTER = {"direct_x": "x", "direct_y": "y", "absolute_x": "x", "absolute_y": "y"}


def index_operand(structs, offset, regs, mode):
    struct = structs.get(regs.get(INDEX_REGISTER[mode])) if regs else None
    found = struct.field_at(offset) if struct is not None else None
    if found is None:
        return None
    name, inner = found
    return name, f"{name}+{inner}" if inner else name


def direct_operand(ram, structs, offset, d, mode, regs=None):
    if mode not in DIRECT_MODES or d is None:
        return None
    if mode == "direct_x_indirect" and d != 0:
        return None
    if mode in ("direct_x", "direct_y"):
        if isinstance(d, int) and d == 0:
            found = index_operand(structs, offset, regs, mode)
            return ("index", *found) if found else None
        struct = direct_page_struct(structs, d)
        if struct is None or not struct.array_at(offset):
            return None
        return ("struct", *struct_operand(structs, offset, d))
    if d == 0 and not isinstance(d, str):
        found = ram.name(0x7E0000 | offset)
        return ("ram", *found) if found else None
    found = struct_operand(structs, offset, d)
    return ("struct", *found) if found else None


def hardware_operand(addr, db, mode):
    if mode in LONG_DATA_MODES:
        bank, offset = addr >> 16, addr & 0xFFFF
        if bank not in SYSTEM_BANKS:
            return None
        name = HARDWARE.get(offset)
        if name is None:
            return None
        return name, f"{name}|${bank << 16:06X}" if bank else name
    if mode not in OPERAND_MODES or db not in SYSTEM_BANKS:
        return None
    name = HARDWARE.get(addr)
    return (name, name) if name else None


def jump_target(instr):
    if instr.target is not None:
        return instr.target, 0
    if instr.opcode in ABSOLUTE_JUMPS:
        return (instr.addr & 0xFF0000) | instr.operand, 0
    if instr.opcode in LONG_JUMPS:
        return split_mirror(instr.operand)
    return None


def format_instr(instr, names=None, pointers=None, covered=None, data_refs=None, operands=None):
    mn = instr.mnemonic.lower()
    mode = instr.mode
    op = instr.operand
    if mode == "implied":
        return mn
    if mode == "accumulator":
        return f"{mn} a"
    if mode == "immediate8":
        return f"{mn} #${op:02X}"
    if mode in ("immediate_m", "immediate_x"):
        if instr.size == 2:
            return f"{mn}.b #${op:02X}"
        dest = pointers.get(instr.addr) if pointers else None
        if dest is not None and names and dest in names:
            mask = "" if dest >> 16 == instr.addr >> 16 else "&$FFFF"
            return f"{mn}.w #{names[dest]}{mask}"
        return f"{mn}.w #${op:04X}"
    if mode == "block_move":
        return f"{mn} ${op & 0xFF:02X},${op >> 8:02X}"
    if mode in ("relative", "relative_long"):
        if names and op in names:
            return f"{mn} {names[op]}"
        width = 0xFF if mode == "relative" else 0xFFFF
        raw = (op - (instr.addr + instr.size)) & width
        return f"{mn} ${raw:0{2 if mode == 'relative' else 4}X}"
    ref = data_refs.get(instr.addr) if data_refs else None
    if ref and mode == "absolute_x_indirect":
        return f"{mn}.w ({ref[1]},x)"
    if ref:
        target, text, mirror = ref
        mask = "&$FFFF" if mode in ABSOLUTE_DATA_MODES and target >> 16 != instr.addr >> 16 else ""
        suffix = f"|${mirror:06X}" if mirror else ""
        return f"{mn}{SUFFIX[mode]} {text}{mask}{suffix}{INDEX.get(mode, '')}"
    named = operands.get(instr.addr) if operands else None
    if named and mode in DIRECT_MODES:
        return f"{mn}{SUFFIX[mode]} " + OPERAND[mode].replace("${:02X}", named)
    if named:
        return f"{mn}{SUFFIX[mode]} {named}{INDEX.get(mode, '')}"
    target = jump_target(instr)
    suffix = f"|${target[1]:06X}" if target and target[1] else ""
    if target and names and target[0] in names:
        return f"{mn}{SUFFIX[mode]} {names[target[0]]}{suffix}"
    if target and names and covered and target[0] in covered:
        start = covered[target[0]]
        return f"{mn}{SUFFIX[mode]} {names[start]}+{target[0] - start}{suffix}"
    return f"{mn}{SUFFIX[mode]} " + OPERAND[mode].format(op)


def code_target(instr):
    if instr.mode in ("relative", "relative_long"):
        return instr.operand
    target = jump_target(instr)
    return target[0] if target else None


def _db_lines(data):
    for i in range(0, len(data), 16):
        yield "db " + ",".join(f"${b:02X}" for b in data[i:i + 16])


def _label(symbols, addr):
    name = symbols.name_for(addr)
    return name if name else f"code_{addr:06X}"


def _table_entries(rom, use, blocks):
    size = 3 if use.long else 2
    pc = snes_to_pc(use.table)
    for i in range(use.count):
        at = use.table + i * use.stride
        raw = int.from_bytes(rom[pc + i * use.stride:pc + i * use.stride + size], "little")
        if use.long:
            target, mirror = split_mirror(raw)
            yield at, 3, target, mirror
        else:
            yield at, 2, blocks.to_rom((use.bank << 16) | raw), 0


def _data_text(names, offset_words, target):
    if target - 1 in offset_words:
        return f"{names[target - 1]}+1"
    return names[target]


def _entry_line(is_long, name, target, mirror, home_bank):
    if is_long:
        return f"dl {name}" + (f"|${mirror:06X}" if mirror else "")
    mask = "" if target >> 16 == home_bank else "&$FFFF"
    return f"dw {name}{mask}"


@dataclass
class Placed:
    by_bank: dict = field(default_factory=dict)
    starts: set = field(default_factory=set)
    covered: dict = field(default_factory=dict)
    skipped: int = 0
    named: set = field(default_factory=set)


@dataclass
class Tables:
    items: dict = field(default_factory=dict)
    written: int = 0
    skipped: int = 0
    skipped_entries: int = 0
    data_words: int = 0
    long_words: int = 0


def _place(rom, cm, symbols):
    placed = Placed()
    banks = len(rom) // 0x8000
    end_of = {}
    inline_bytes = {
        start + i for start, length in cm.inline_data.items() for i in range(length)
    }
    for addr in sorted(cm.instrs):
        instr = cm.instrs[addr]
        bank = addr >> 16
        top = end_of.get(bank, 0)
        if any(b in inline_bytes for b in range(addr, addr + instr.size)):
            placed.skipped += 1
            continue
        if addr < top or (addr & 0xFFFF) + instr.size > 0x10000 or bank >= banks:
            placed.skipped += 1
            continue
        end_of[bank] = addr + instr.size
        placed.by_bank.setdefault(bank, []).append(instr)
    for group in placed.by_bank.values():
        for i in group:
            placed.starts.add(i.addr)
            for b in range(i.addr, i.addr + i.size):
                placed.covered[b] = i.addr
    placed.named = {a for a in symbols.rom if a in placed.starts}
    return placed


def _select_tables(rom, cm, placed):
    tables = Tables()
    covered = {}
    for use in cm.tables.values():
        size = 3 if use.long else 2
        span = range(use.table, use.table + (use.count - 1) * use.stride + size)
        items = list(_table_entries(rom, use, cm.ram_blocks)) if use.count >= 1 and use.stride >= size else []
        crosses = any(
            (at & 0xFFFF) < 0x8000 or (at & 0xFFFF) + sz > 0x10000 for at, sz, _, _ in items
        )
        clashes = any(
            covered.get(b, (at, sz)) != (at, sz)
            for at, sz, _, _ in items
            for b in range(at, at + sz)
        )
        if (
            not items
            or crosses
            or clashes
            or snes_to_pc(use.table) + len(span) > len(rom)
            or any(b in placed.covered for b in span)
        ):
            tables.skipped += 1
            tables.skipped_entries += max(use.count, 0)
            continue
        tables.written += 1
        for at, sz, target, mirror in items:
            covered.update((b, (at, sz)) for b in range(at, at + sz))
            tables.items[at] = (use, sz, target, mirror)
    return tables


def _inside_table(target, placed, covered, declared, declared_starts, span):
    if target in placed.covered or target in span:
        return True
    if declared.get(target, target) != target:
        return True
    return target in covered and target not in declared_starts


def _select_data_tables(rom, cm, placed, tables):
    targets = set()
    starts = set()
    covered = {b: at for at, (_, sz, _, _) in tables.items.items() for b in range(at, at + sz)}
    declared = {}
    lone = len(cm.data_tables) + len(cm.long_data_tables)
    declared_tables = [(dt.table, dt.count, 2, dt.bank) for dt in cm.data_tables]
    declared_tables += [(lt.table, lt.count, 3, None) for lt in cm.long_data_tables]
    declared_tables += [(at, 1, 3 if bank is None else 2, bank) for at, bank in cm.pointer_words.items()]
    for raw_table, count, size, _ in declared_tables:
        first = canonical(raw_table)
        for b in range(first, first + size * count):
            declared.setdefault(b, first)
    declared_starts = set(declared.values())
    for number, (raw_table, count, size, bank) in enumerate(declared_tables):
        table = canonical(raw_table)
        tpc = snes_to_pc(table)
        span = range(table, table + size * count)
        words = [int.from_bytes(rom[tpc + size * i:tpc + size * i + size], "little") for i in range(count)]
        if bank is None:
            found = [canonical(w) for w in words]
            mirrors = [w & 0x800000 for w in words]
        else:
            found = [canonical((bank << 16) | w) for w in words]
            mirrors = [0] * count
        bad = (
            tpc + size * count > len(rom)
            or (table & 0xFFFF) < 0x8000
            or (table & 0xFFFF) + size * count > 0x10000
            or any(b in placed.covered or b in covered for b in span)
            or any((w & 0xFFFF) < 0x8000 or pc_or_none(rom, t) is None for w, t in zip(words, found))
            or any(_inside_table(t, placed, covered, declared, declared_starts, span) for t in found)
        )
        if bad:
            tables.skipped += 1
            tables.skipped_entries += count
            continue
        tables.written += 1
        use = DataUse(table, count, bank if bank is not None else table >> 16, bank is None, size)
        if number < lone:
            starts.add(table)
        for i, (target, mirror) in enumerate(zip(found, mirrors)):
            at = table + size * i
            covered.update((b, at) for b in range(at, at + size))
            tables.items[at] = (use, size, target, mirror)
            targets.add(target)
            if bank is None:
                tables.long_words += 1
            else:
                tables.data_words += 1
    return targets, starts


def _select_vectors(rom, placed, tables, blocks):
    if len(rom) < 0x8000:
        return {}
    table_cover = {b for at, (_, sz, _, _) in tables.items.items() for b in range(at, at + sz)}
    found = {}
    for at in range(VECTORS_START, VECTORS_END, 2):
        target = blocks.to_rom(int.from_bytes(rom[snes_to_pc(at):snes_to_pc(at) + 2], "little"))
        if (
            target in placed.starts
            and at not in placed.covered
            and at + 1 not in placed.covered
            and at not in table_cover
            and at + 1 not in table_cover
        ):
            found[at] = target
    return found


@dataclass
class BankContext:
    rom: bytes
    placed: Placed
    names: dict
    pointer_sites: dict
    table_lines: dict
    data_names: dict = field(default_factory=dict)
    data_refs: dict = field(default_factory=dict)
    asset_at: dict = field(default_factory=dict)
    overrides: dict = field(default_factory=dict)
    mark: tuple = None
    operands: dict = field(default_factory=dict)
    block_edges: dict = field(default_factory=dict)
    local: LocalLabels = field(default_factory=LocalLabels)

    @cached_property
    def data_points(self):
        mark_at = self.mark[0] if self.mark else None
        points = set(self.table_lines) | set(self.data_names) | set(self.asset_at) | set(self.block_edges) | {mark_at}
        return sorted(a for a in points if a is not None)


def _render_bank(ctx, bank):
    rom = ctx.rom
    placed = ctx.placed
    names = ctx.names
    table_lines = ctx.table_lines
    data_names = ctx.data_names
    asset_at = ctx.asset_at

    mark_at = ctx.mark[0] if ctx.mark else None
    all_points = ctx.data_points

    local = ctx.local
    code_labels = sorted(a for a in names if a >> 16 == bank)

    def scope_mark(at):
        following = bisect_left(code_labels, at)
        return "#" if following < len(code_labels) and code_labels[following] in local.short else ""

    def data_lines(start_addr, end_addr):
        cursor = start_addr
        for at in all_points[bisect_left(all_points, start_addr):bisect_left(all_points, end_addr)]:
            if at > cursor:
                pc = snes_to_pc(cursor)
                yield from _db_lines(rom[pc:pc + at - cursor])
                cursor = at
            yield from ctx.block_edges.get(at, ())
            if at == mark_at:
                yield ctx.mark[1] + ":"
            if at in data_names:
                yield scope_mark(at) + data_names[at] + ":"
            if at in table_lines:
                yield table_lines[at][1]
                cursor = at + table_lines[at][0]
            if at in asset_at:
                yield f'incbin "../assets/{asset_at[at].name}.bin"'
                cursor = asset_at[at].end
        if cursor < end_addr:
            pc = snes_to_pc(cursor)
            yield from _db_lines(rom[pc:pc + end_addr - cursor])

    lines = [f"org ${bank:02X}8000"]
    pos = bank << 16 | 0x8000
    scope = None
    end = pos + 0x8000
    for instr in placed.by_bank.get(bank, []):
        addr = instr.addr
        if addr > pos:
            lines.extend(data_lines(pos, addr))
        lines.extend(ctx.block_edges.get(addr, ()))
        if ctx.mark and addr == ctx.mark[0]:
            lines.append(ctx.mark[1] + ":")
        if addr in names:
            lines.append(local.short.get(addr, names[addr]) + ":")
            scope = local.owner.get(addr, addr)
        line = ctx.overrides.get(addr) or format_instr(instr, names, ctx.pointer_sites, placed.covered, ctx.data_refs, ctx.operands)
        target = code_target(instr)
        if target in local.short and local.owner[target] == scope:
            line = line.replace(names[target], local.short[target])
        lines.append(line)
        pos = addr + instr.size
    if pos < end:
        lines.extend(data_lines(pos, end))
    lines.extend(ctx.block_edges.get(end, ()) if end & 0xFFFF == 0 else ())
    return lines


def _check_assets(assets, placed, names, data_names, table_lines, symbols):
    label_addrs = sorted(set(names) | set(data_names) | set(symbols.rom))
    ordered = sorted((at, index, at + size) for index, (at, (size, _)) in enumerate(table_lines.items()))
    span_starts = [lo for lo, _, _ in ordered]
    reach = []
    top = 0
    for _, _, hi in ordered:
        top = max(top, hi)
        reach.append(top)
    covered = placed.covered
    rom_symbols = symbols.rom
    for asset in assets:
        start = asset.start
        end = asset.end
        for b in range(start, end):
            if b in covered:
                raise ValueError(f"asset {asset.name}: instruction at ${covered[b]:06X} overlaps it")
        first = bisect_left(label_addrs, start)
        if first < len(label_addrs) and label_addrs[first] == start:
            if start in rom_symbols and start not in names and start not in data_names:
                raise ValueError(f"asset {asset.name}: label {rom_symbols.get(start) or names.get(start) or data_names.get(start)} at ${start:06X} inside it")
            first += 1
        for a in label_addrs[first:bisect_left(label_addrs, end)]:
            raise ValueError(f"asset {asset.name}: label {rom_symbols.get(a) or names.get(a) or data_names.get(a)} at ${a:06X} inside it")
        i = bisect_left(span_starts, end) - 1
        best = None
        while i >= 0 and reach[i] > start:
            lo, index, hi = ordered[i]
            if hi > start and (best is None or index < best[0]):
                best = (index, lo)
            i -= 1
        if best is not None:
            raise ValueError(f"asset {asset.name}: table entry at ${best[1]:06X} inside it")


@dataclass
class MarkContext:
    asset_names: frozenset
    spans: dict


def _mark_context(tables, assets):
    spans = {}
    for entry_at, (use, size, _, _) in tables.items.items():
        low, high = spans.get(use.table, (use.table, use.table))
        spans[use.table] = (low, max(high, entry_at + size))
    return MarkContext(
        frozenset(asset.name for asset in assets),
        spans,
    )


def _mark_error(at, placed, tables, names, data_names, table_lines, assets, context=None):
    if at in placed.starts:
        return None
    if at in placed.covered:
        return f"inside instruction at {fmt_addr(placed.covered[at])}"
    for asset in assets:
        if asset.start < at < asset.end:
            return f"inside asset {asset.name}"
    context = context or _mark_context(tables, assets)
    for asset in assets:
        if asset.start == at and at & 0xFFFF == 0x8000 and asset.name.endswith("_b") and f"{asset.name[:-2]}_a" in context.asset_names:
            return f"inside bank-crossing asset {asset.name[:-2]}"
    for start, (low, high) in context.spans.items():
        if low < at < high:
            return f"inside table {data_names.get(start) or names.get(start) or fmt_addr(start)}"
    for entry_at, (size, _) in table_lines.items():
        if entry_at < at < entry_at + size:
            return f"inside table entry at {fmt_addr(entry_at)}"
    return None


def _plan_operands(cm, symbols, structs, placed, data_plan, overrides, written):
    ram = RamNames(symbols)
    operands = {}
    ram_defs = {}
    hardware_defs = {}
    struct_defs = {}
    offsets = {f.name: f.offset for s in structs.values() for f in s.fields}
    for instr in (i for group in placed.by_bank.values() for i in group):
        addr = instr.addr
        if instr.mode in DIRECT_MODES and addr not in overrides:
            found = direct_operand(ram, structs, instr.operand, cm.direct_page.get(addr), instr.mode, cm.index_regs.get(addr))
            if found is None:
                continue
            kind, base, text = found
            if kind == "ram":
                ram_defs[base] = symbols.addr_for(base)
                written.ram_operands += 1
            elif kind == "index":
                struct_defs[base] = offsets[base]
                written.index_struct_operands += 1
            else:
                struct_defs[base] = offsets[base]
                written.struct_operands += 1
            operands[addr] = text
            continue
        if (
            instr.mode not in OPERAND_MODES
            or instr.opcode in ABSOLUTE_JUMPS
            or instr.opcode in LONG_JUMPS
            or instr.opcode == PUSH_EFFECTIVE_ADDRESS
            or addr in data_plan
            or addr in overrides
        ):
            continue
        db = cm.data_bank.get(addr)
        if instr.mode in INDEXED_ABSOLUTE and instr.operand < 0x0100 and db is not None and (db in SYSTEM_BANKS or db == 0x7E):
            found = index_operand(structs, instr.operand, cm.index_regs.get(addr), instr.mode)
            if found is not None:
                base, text = found
                struct_defs[base] = offsets[base]
                written.index_struct_operands += 1
                operands[addr] = text
                continue
        found = None
        if addr in cm.indexed_bases:
            found = indexed_base_operand(symbols, cm.indexed_bases[addr], instr.operand, db, instr.mode)
        if found is None:
            found = ram_operand(ram, instr.operand, db, instr.mode)
        if found is not None:
            base, text = found
            ram_defs[base] = symbols.addr_for(base)
            written.ram_operands += 1
        else:
            found = hardware_operand(instr.operand, db, instr.mode)
            if found is None:
                continue
            base, text = found
            hardware_defs[base] = HARDWARE_BY_NAME[base]
            written.hardware_operands += 1
        operands[addr] = text
    return operands, ram_defs, hardware_defs, struct_defs


@dataclass
class Plan:
    written: Emitted
    placed: Placed
    names: dict
    pointer_sites: dict
    table_lines: dict
    data_names: dict
    data_plan: dict
    asset_at: dict
    overrides: dict
    tables: object
    local: LocalLabels = field(default_factory=LocalLabels)


def _sound_lines(rom, sound, written):
    lines, written.raw_sound_words = sound_lines(rom, sound)
    return lines


def _name_data(cm, symbols, structs, placed, tables, labels, data_plan, pointer_plan, routines, names, parts):
    owners = sorted((set(routines) | placed.named) & placed.starts)
    readers = {}
    jumpers = {}
    words = {}
    operands = _plan_operands(cm, symbols, structs, placed, data_plan, {}, Emitted())[0]
    for instr in (i for bank in sorted(placed.by_bank) for i in placed.by_bank[bank]):
        if instr.addr in data_plan:
            target, base, _ = data_plan[instr.addr]
            label = target if base is None else base
        elif instr.addr in pointer_plan:
            label = pointer_plan[instr.addr][0]
        else:
            continue
        place = bisect_right(owners, instr.addr) - 1
        owner = owners[place] if place >= 0 and owners[place] >> 16 == instr.addr >> 16 else None
        users = jumpers if instr.mode == "absolute_x_indirect" else readers
        users.setdefault(label, []).append(symbols.name_for(owner) if owner is not None else None)
        word = stored_in(instr, cm.instrs, operands)
        if word:
            words.setdefault(label, word)
    sites = [(at, target) for at, (use, _, target, _) in tables.items.items() if isinstance(use, DataUse)]
    sites += [(at, target) for at, (target, _) in cm.offset_words.items()]
    sites += [(at, target) for at, (target, _) in cm.pointer_bytes.items()]
    known = {a: symbols.rom[a] for a in labels if a in symbols.rom}
    return plan_data_names(labels, known, readers, jumpers, sites, set(symbols.by_name) | set(names.values()), words, parts)


def _plan(rom, cm, symbols, assets, mark, structs=None, routines=None):
    written = Emitted()
    placed = _place(rom, cm, symbols)
    written.skipped = placed.skipped
    starts = placed.starts
    wanted = {a for a in cm.labels if a in starts} | placed.named
    refs = {}
    for instr in (i for group in placed.by_bank.values() for i in group):
        refs.setdefault(code_target(instr), []).append(instr.addr)
        if instr.mode in ("relative", "relative_long"):
            if instr.operand in starts:
                wanted.add(instr.operand)
            else:
                written.raw_branches += 1
        elif instr.addr not in cm.stale_calls:
            target = jump_target(instr)
            if target:
                if target[0] in starts:
                    wanted.add(target[0])
                elif target[0] in placed.covered:
                    wanted.add(placed.covered[target[0]])
                else:
                    written.raw_jumps += 1
    tables = _select_tables(rom, cm, placed)
    data_table_targets, data_table_starts = _select_data_tables(rom, cm, placed, tables)
    for at, target in cm.distances.items():
        tables.items[at] = (DataUse(at, 1, at >> 16, True, 3), 3, target, 0)
        data_table_targets.add(target)
    written.data_table_words = tables.data_words
    written.long_data_table_words = tables.long_words
    written.tables_written = tables.written
    written.tables_skipped = tables.skipped
    written.raw_table_words += tables.skipped_entries
    for at, (use, sz, target, mirror) in tables.items.items():
        if target in starts:
            wanted.add(target)
    pointer_sites = {
        a: d for a, d in cm.code_pointer_sites.items() if a in starts and d in starts
    }
    wanted.update(pointer_sites.values())
    written.code_pointers_labelled = len(pointer_sites)
    half_sites = {
        a: (d, part)
        for a, (d, part) in cm.code_pointer_half_sites.items()
        if a in starts and d in starts
    }
    wanted.update(d for d, _ in half_sites.values())
    written.code_pointer_halves_labelled = len(half_sites)
    vectors = _select_vectors(rom, placed, tables, cm.ram_blocks)
    wanted.update(vectors.values())
    data_plan, data_targets, indirect_only = plan_data(rom, cm, placed, tables, wanted, written, assets)
    pointer_plan, pointer_labels = plan_data_pointers(rom, cm, placed, tables, assets, wanted)
    written.data_pointer_immediates = len(pointer_plan)
    names = {a: _label(symbols, a) for a in wanted}
    local = LocalLabels()
    if routines is not None:
        local = plan_local_labels(wanted, routines, names, refs, symbols.rom)
        names.update(local.full)
    table_lines = {}
    for at, (use, sz, target, mirror) in tables.items.items():
        if isinstance(use, DataUse):
            continue
        if target in names:
            table_lines[at] = (sz, _entry_line(use.long, names[target], target, mirror, use.table >> 16))
        else:
            pc = snes_to_pc(at)
            raw = int.from_bytes(rom[pc:pc + sz], "little")
            written.raw_table_words += raw != 0
            table_lines[at] = (sz, f"{'dl' if use.long else 'dw'} ${raw:0{2 * sz}X}")
    for at, target in vectors.items():
        table_lines[at] = (2, f"dw {names[target]}")
    offset_labels = {a for pair in cm.offset_words.values() for a in pair}
    data_targets = data_targets | data_table_targets | data_table_starts | pointer_labels | offset_labels
    data_targets = {a - 1 if a - 1 in cm.offset_words else a for a in data_targets}
    cx4_labels = set(map(cm.cx4.address, cm.cx4.labels)) if cm.cx4 else set()
    byte_targets = {t for t, _ in cm.pointer_bytes.values()} - cx4_labels
    planned = {}
    if routines is not None:
        planned = _name_data(cm, symbols, structs or {}, placed, tables, data_targets | byte_targets, data_plan, pointer_plan, routines, names, data_table_starts)
    data_names = data_label_names(
        symbols, data_targets, indirect_only - data_table_targets - data_table_starts - pointer_labels - offset_labels, planned
    )
    for at, (use, sz, target, mirror) in tables.items.items():
        if isinstance(use, DataUse):
            table_lines[at] = (sz, _entry_line(use.long, _data_text(data_names, cm.offset_words, target), target, mirror, use.table >> 16))
    for at, (target, origin) in cm.offset_words.items():
        if at in table_lines or at + 1 in table_lines or at in placed.covered or at + 1 in placed.covered:
            raise ValueError(f"offset word at {fmt_addr(at)} overlaps a table or code")
        text = f"{_data_text(data_names, cm.offset_words, target)}-{data_names[origin]}"
        table_lines[at] = (2, f"dw {text}" if target >= origin else f"dw ({text})&$FFFF")
    written.offset_words = len(cm.offset_words)
    data_names.update(data_label_names(symbols, byte_targets, set(), planned))
    if len(rom) >= 0x8000 and HEADER_AT not in placed.covered and HEADER_AT not in tables.items:
        data_names[HEADER_AT] = "rom_header"
    if cm.cx4:
        cx4_names = emit_cx4.label_names(cm.cx4, symbols)
        cx4_lines, written.cx4_raw_words = emit_cx4.program_lines(rom, cm.cx4, cx4_names)
        emit_cx4.check_clear(cm.cx4, placed.covered, table_lines, data_names)
        table_lines.update(cx4_lines)
        data_names.update(cx4_names)
    if cm.sound:
        for start, line in _sound_lines(rom, cm.sound, written).items():
            table_lines[start] = line
    if routines is not None:
        for addr, name in symbols.rom.items():
            if addr not in placed.covered and addr not in names and addr not in tables.items:
                data_names.setdefault(addr, name)
    for at, target in cm.distances.items():
        table_lines[at] = (3, f"dl {data_names[target]}-${at >> 16:02X}8000")
    for at, (target, shift) in cm.pointer_bytes.items():
        if at in table_lines or at in placed.covered:
            raise ValueError(f"pointer byte at {fmt_addr(at)} overlaps a table or code")
        name = data_names[target]
        table_lines[at] = (1, f"db ({name}>>{shift})&$FF" if shift else f"db {name}&$FF")
    written.data_labels = len(data_names)
    emitted_names = set(names.values()) | set(data_names.values())
    written.unplaced = sum(1 for name in set(symbols.rom.values()) if name not in emitted_names)
    overrides = {a: format_instr(cm.instrs[a]) for a in cm.stale_calls if a in starts}
    for a, (dest, part) in half_sites.items():
        mn = cm.instrs[a].mnemonic.lower()
        expr = f"({names[dest]}>>8)&$FF" if part == "hi" else f"{names[dest]}&$FF"
        overrides[a] = f"{mn}.b #{expr}"
    for a, (anchor, offset, part) in pointer_plan.items():
        instr = cm.instrs[a]
        mn = instr.mnemonic.lower()
        text = names[anchor] if anchor in names else data_names[anchor]
        if offset:
            text = f"{text}+{offset}"
        if part == "bank":
            expr = f"({text}>>16)|$80" if instr.operand & 0x80 else f"{text}>>16"
            overrides[a] = f"{mn}.b #{expr}"
        elif part in ("hi_byte", "lo_byte"):
            whole = f"({text})" if offset else text
            expr = f"({whole}>>8)&$FF" if part == "hi_byte" else f"{whole}&$FF"
            overrides[a] = f"{mn}.b #{expr}"
        elif mn == "pea":
            overrides[a] = f"pea.w {text}&$FFFF"
        else:
            overrides[a] = f"{mn}.w #{text}&$FFFF"
    operands, ram_defs, hardware_defs, struct_defs = _plan_operands(cm, symbols, structs or {}, placed, data_plan, overrides, written)
    _check_assets(assets, placed, names, data_names, table_lines, symbols)
    asset_at = {a.start: a for a in assets}
    mark_data = False
    written.mark = mark
    if mark is not None:
        written.mark_error = _mark_error(mark[0], placed, tables, names, data_names, table_lines, assets)
        mark_data = written.mark_error is None and mark[0] not in placed.starts
        written.mark_data = mark_data
    written.operand_plan = operands
    written.ram_defs = ram_defs
    written.hardware_defs = hardware_defs
    written.struct_defs = struct_defs
    return Plan(written, placed, names, pointer_sites, table_lines, data_names, data_plan, asset_at, overrides, tables, local)


def all_data_names(rom, cm, symbols, structs, routines):
    return _plan(rom, cm, symbols, (), None, structs, routines).data_names


def plan_mark(rom, cm, symbols, assets, at, label="m", structs=None):
    return _plan(rom, cm, symbols, assets, (at, label), structs)


def mark_checker(rom, cm, symbols, assets, structs=None):
    plan = _plan(rom, cm, symbols, assets, None, structs)
    context = _mark_context(plan.tables, assets)
    return lambda at: _mark_error(
        at, plan.placed, plan.tables, plan.names, plan.data_names, plan.table_lines, assets, context
    )


def mark_problem(rom, cm, symbols, assets, at, structs=None):
    return mark_checker(rom, cm, symbols, assets, structs)(at)


def _write_or_remove(path, lines):
    if lines:
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write("".join(f"{line}\n" for line in lines))
    elif os.path.exists(path):
        os.remove(path)


def _remove_stale_pieces(out_dir, keep):
    for folder, _, names in os.walk(out_dir, topdown=False):
        if os.path.samefile(folder, out_dir):
            continue
        for name in names:
            path = os.path.join(folder, name)
            if name.endswith(".asm") and os.path.relpath(path, out_dir).replace("\\", "/") not in keep:
                os.remove(path)
        if not os.listdir(folder):
            os.rmdir(folder)


def _block_edges(blocks, load_names):
    edges = {}
    for block in blocks.blocks:
        start = canonical(block.source)
        if start in load_names:
            edges.setdefault(start, []).append(load_names[start] + ":")
        edges.setdefault(start, []).append(f"base ${block.run:06X}")
        edges.setdefault(start + block.size, []).append("base off")
    return edges


def emit(rom, cm, symbols, out_dir, assets=(), mark=None, plan=None, structs=None, layout=(), routines=None):
    out_dir = str(out_dir)
    os.makedirs(out_dir, exist_ok=True)
    banks = len(rom) // 0x8000
    plan = plan or _plan(rom, cm, symbols, assets, mark, structs, routines)
    written, placed, names, pointer_sites, table_lines = plan.written, plan.placed, plan.names, plan.pointer_sites, plan.table_lines
    data_names, data_plan, asset_at, overrides = plan.data_names, plan.data_plan, plan.asset_at, plan.overrides
    mark = written.mark
    blocks = cm.ram_blocks
    instr_modes = {i.addr: i.mode for group in placed.by_bank.values() for i in group}
    data_refs = {}
    load_names = {}
    for addr, (target, offset_from, mirror) in data_plan.items():
        block = blocks.block_at(target) if instr_modes[addr] != "absolute_x_indirect" else None
        if block is not None:
            start = canonical(block.source)
            load_names[start] = f"load_{symbols.name_for(start) or f'{start:06X}'}"
            text = load_names[start] + (f"+{target - start}" if target != start else "")
        elif offset_from is None:
            text = names[target] if target in names else data_names[target]
        else:
            base = names[offset_from] if offset_from in names else data_names[offset_from]
            text = f"{base}+{target - offset_from}"
        data_refs[addr] = (target, text, mirror)
    edges = _block_edges(blocks, load_names)
    if cm.cx4:
        edges.setdefault(cm.cx4.start, []).append("cx4_program:")
    ctx = BankContext(rom, placed, names, pointer_sites, table_lines, data_names, data_refs, asset_at, overrides, mark if mark is not None and written.mark_error is None else None, written.operand_plan, edges, plan.local)
    for piece in layout:
        if piece.bank >= banks:
            raise ValueError(f"layout piece {piece.path} is in bank ${piece.bank:02X}, past the end of the ROM")
    _remove_stale_pieces(out_dir, {piece.path for piece in layout})
    for bank in range(banks):
        lines, pieces = split_bank(bank, _render_bank(ctx, bank), layout)
        path = os.path.join(out_dir, f"bank_{bank:02X}.asm")
        write_lines(path, lines)
        written.append(path)
        for name, piece_lines in pieces.items():
            piece_path = os.path.join(out_dir, *name.split("/"))
            write_lines(piece_path, piece_lines)
            written.append(piece_path)
    _write_or_remove(
        os.path.join(out_dir, "hardware.asm"),
        [f"{n} = ${a:06X}" for n, a in sorted(written.hardware_defs.items(), key=lambda kv: kv[1])],
    )
    _write_or_remove(
        os.path.join(out_dir, "structs.asm"),
        [f"{n} = ${o:02X}" for n, o in sorted(written.struct_defs.items(), key=lambda kv: (kv[1], kv[0]))],
    )
    _write_or_remove(os.path.join(out_dir, "cx4.asm"), macro_lines() if cm.cx4 else [])
    main = (
        ["lorom"]
        + (['incsrc "cx4.asm"'] if cm.cx4 else [])
        + ([SWAP] if cm.sound else [])
        + (['incsrc "hardware.asm"'] if written.hardware_defs else [])
        + (['incsrc "structs.asm"'] if written.struct_defs else [])
        + [f"{n} = ${a:06X}" for n, a in sorted(written.ram_defs.items(), key=lambda kv: kv[1])]
        + [f'incsrc "bank_{b:02X}.asm"' for b in range(banks)]
    )
    main_path = os.path.join(out_dir, "main.asm")
    with open(main_path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(main) + "\n")
    written.insert(0, main_path)
    return written
