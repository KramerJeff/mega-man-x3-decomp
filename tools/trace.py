import heapq
import os
from dataclasses import dataclass, field
from typing import NamedTuple

from tools.cx4_trace import trace_cx4
from tools.sound import trace_sound
from tools.decode import decode, instr_size
from tools.flag_flow import KEPT, FlagFlow, apply
from tools.hints import CodePointer, CodeTable, DataPointer, DataPointerHalves, Entry, HALF_LOADS, POINTER_MNEMONICS, Hints, JumpTable, expand_long_record_pointers, expand_record_pointers, load_hints, load_project_hints, parse_addr
from tools.offset_words import walk
from tools.ram_code import RamBlocks
from tools.rom import ROOT, canonical, fmt_addr, pc_or_none, snes_to_pc
from tools.pointer_tables import walk_tables
from tools.structs import common_struct, load_project_structs, slot_struct


@dataclass
class Stop:
    addr: int
    reason: str


@dataclass
class Conflict:
    addr: int
    first: tuple
    second: tuple


class Waiting(NamedTuple):
    callees: list
    after: int
    m8: bool
    x8: bool
    stack: tuple


@dataclass
class TableUse:
    table: int
    count: int
    stride: int
    long: bool
    bank: int
    kind: str


@dataclass
class CodeMap:
    instrs: dict = field(default_factory=dict)
    flags: dict = field(default_factory=dict)
    labels: set = field(default_factory=set)
    conflicts: list = field(default_factory=list)
    mixed_flags: list = field(default_factory=list)
    stops: list = field(default_factory=list)
    auto_tables: list = field(default_factory=list)
    inline_data: dict = field(default_factory=dict)
    unused_hints: list = field(default_factory=list)
    tables: dict = field(default_factory=dict)
    code_pointer_sites: dict = field(default_factory=dict)
    code_pointer_half_sites: dict = field(default_factory=dict)
    data_pointer_sites: dict = field(default_factory=dict)
    data_pointer_pair_sites: dict = field(default_factory=dict)
    data_pointer_half_sites: dict = field(default_factory=dict)
    data_tables: list = field(default_factory=list)
    long_data_tables: list = field(default_factory=list)
    pointer_words: dict = field(default_factory=dict)
    pointer_bytes: dict = field(default_factory=dict)
    distances: dict = field(default_factory=dict)
    data_bank: dict = field(default_factory=dict)
    indirect_targets: dict = field(default_factory=dict)
    seeds: set = field(default_factory=set)
    code_table_spans: list = field(default_factory=list)
    callee_db_exit: dict = field(default_factory=dict)
    callee_db_exits: dict = field(default_factory=dict)
    reset_path: set = field(default_factory=set)
    direct_page: dict = field(default_factory=dict)
    index_regs: dict = field(default_factory=dict)
    indexed_bases: dict = field(default_factory=dict)
    not_routines: set = field(default_factory=set)
    offset_words: dict = field(default_factory=dict)
    dropping_callees: set = field(default_factory=set)
    stale_calls: set = field(default_factory=set)
    unused: set = field(default_factory=set)
    kept_callees: set = field(default_factory=set)
    ram_blocks: RamBlocks = field(default_factory=RamBlocks)
    cx4: object = None
    sound: object = None

    def add_table(self, use):
        known = self.tables.get(use.table)
        if known is None or use.count > known.count:
            self.tables[use.table] = use

    @classmethod
    def empty(cls):
        return cls()

    def placed_instrs(self):
        inline = {
            start + i for start, length in self.inline_data.items() for i in range(length)
        }
        return {
            addr: instr
            for addr, instr in self.instrs.items()
            if not any(b in inline for b in range(addr, addr + instr.size))
        }


ENDS_PATH = {"RTS", "RTL", "RTI", "JMP", "JML", "BRA", "BRL", "BRK", "COP", "STP"}
INDIRECT_MODES = {"absolute_indirect", "absolute_indirect_long", "absolute_x_indirect"}


def jump_target(instr):
    if instr.target is not None:
        return instr.target
    if instr.mode == "absolute":
        return canonical((instr.addr & 0xFF0000) | instr.operand)
    return canonical(instr.operand)


def call_targets(cm, instr):
    callees = cm.indirect_targets.get(instr.addr)
    if callees is None:
        callees = [] if instr.mode in INDIRECT_MODES else [jump_target(instr)]
    return callees


def _jump_targets(cm, instr):
    if instr.mode in INDIRECT_MODES:
        return cm.indirect_targets.get(instr.addr, [])
    return [jump_target(instr)]


def _return_address(cm, instr):
    after = instr.addr + instr.size
    return after + cm.inline_data.get(after, 0)


def _callee_set(cm):
    return {c for i in cm.instrs.values() if i.mnemonic in ("JSR", "JSL") for c in call_targets(cm, i) if c in cm.instrs}


MAX_AUTO_ENTRIES = 128
RETURN_OPCODES = (0x60, 0x6B)


def _guess_table(rom, instr, blocks):
    if instr.mode != "absolute_x_indirect":
        return None
    run = blocks.to_run(instr.addr)
    bank = run & 0xFF0000
    base = instr.operand
    after = (run & 0xFFFF) + 3
    ret = pc_or_none(rom, instr.addr + 3)
    returns = ret is not None and rom[ret] in RETURN_OPCODES
    near = base == after or instr.mnemonic == "JSR" and returns and base == after + 1
    if not near and base < 0x8000:
        return None
    lowest = 0x10000
    count = 0
    pos = base
    while count < MAX_AUTO_ENTRIES:
        if pos + 2 > lowest:
            break
        tpc = pc_or_none(rom, blocks.to_rom(bank | pos))
        if tpc is None or tpc + 2 > len(rom):
            break
        word = int.from_bytes(rom[tpc:tpc + 2], "little")
        if word < 0x8000 and blocks.to_rom(bank | word) == bank | word:
            break
        if word >= base:
            lowest = min(lowest, word)
        count += 1
        pos += 2
    if count == 0 or not near and lowest - pos > 1:
        return None
    return JumpTable(instr.addr, blocks.to_rom(bank | base), count, bank >> 16, True)


def _keep_word_tables(rom, cm, used, declared, width, kind, kept):
    covered = set()
    for table in declared:
        start = canonical(table.table)
        pc = pc_or_none(rom, table.table)
        if pc is None or pc + width * table.count > len(rom):
            cm.stops.append(Stop(start, "bad_hint"))
            continue
        used.add((kind, start))
        kept.append(table)
        covered.update(range(start, start + width * table.count))
    return covered


def trace(rom, entries, hints, auto_tables=True, structs=None):
    cm = CodeMap.empty()
    blocks = cm.ram_blocks = RamBlocks(hints.ram_code)
    cm.cx4 = next((trace_cx4(rom, p) for p in hints.cx4_programs), None)
    cm.not_routines = {canonical(a) for a in hints.not_routines}
    for table in hints.offset_tables:
        if table.form:
            cm.offset_words.update(walk(rom, canonical(table.base), table.form).words)
    tables = {canonical(t.at): t for t in hints.jump_tables}
    rejected = {canonical(a) for a in hints.reject}
    pointers = {canonical(p.at): p for p in hints.code_pointers}
    half_sites = {}
    for h in hints.code_pointer_halves:
        half_sites[canonical(h.hi)] = (h, "hi")
        half_sites[canonical(h.lo)] = (h, "lo")
    half_values = {}
    data_pointers = {canonical(p.at): p for p in hints.data_pointers}
    pair_sites = {}
    for pair in hints.data_pointer_pairs:
        pair_sites[canonical(pair.lo)] = (pair, "lo")
        pair_sites[canonical(pair.bank_at)] = (pair, "bank")
    pair_values = {}
    data_half_sites = {}
    for dh in hints.data_pointer_halves:
        data_half_sites[canonical(dh.hi)] = (dh, "hi")
        data_half_sites[canonical(dh.lo)] = (dh, "lo")
    data_half_values = {}
    logged = hints.logged_pointers
    for at, bank in logged.loads.items():
        if at not in pointers and at not in pair_sites and at not in data_pointers:
            data_pointers[at] = DataPointer(at, bank)
    for (lo, hi), bank in logged.halves.items():
        if not {lo, hi} & (half_sites.keys() | pair_sites.keys() | data_half_sites.keys()):
            dh = DataPointerHalves(hi, lo, bank)
            data_half_sites[hi] = (dh, "hi")
            data_half_sites[lo] = (dh, "lo")
    returns = {canonical(k): v for k, v in hints.returns.items()}
    stale_calls = cm.stale_calls = {canonical(a) for a in hints.stale_calls}
    pinned = {canonical(k): v for k, v in hints.flags.items()}
    ram_jumps = {canonical(a) for a in hints.ram_jumps}
    plp_flags = {canonical(k): v for k, v in hints.plp_flags.items()}
    cm.kept_callees = {callee for callee, effect in returns.items() if effect == KEPT}
    flow = FlagFlow(cm, pinned, plp_flags, ram_jumps, call_targets, ENDS_PATH)
    flow.settled.update((callee, {effect}) for callee, effect in returns.items())
    inline_args = {canonical(k): v for k, v in hints.inline_args.items()}
    seen_conflicts = set()
    owner = {}
    seen_overlaps = set()
    work = []
    used = set()
    table_bytes = set()

    def start(entry):
        addr = canonical(entry.addr)
        cm.labels.add(addr)
        cm.seeds.add(addr)
        heapq.heappush(work, (addr, entry.m8, entry.x8, ()))

    for entry in list(entries) + list(hints.entries):
        start(entry)
    live = set()
    unused_code = list(hints.unused_code)

    def target(addr, instr_addr, m8, x8, keep=()):
        if pc_or_none(rom, addr) is None:
            cm.stops.append(Stop(instr_addr, "non_rom_target"))
            return False
        cm.labels.add(addr)
        heapq.heappush(work, (addr, m8, x8, keep))
        return True

    for jt in hints.jump_tables:
        jpc = pc_or_none(rom, jt.table)
        if jt.count >= 1 and jpc is not None and jpc + 2 * jt.count <= len(rom):
            table_bytes.update(range(canonical(jt.table), canonical(jt.table) + 2 * jt.count))

    record_tables = []
    long_record_tables = []
    for rp in hints.record_pointers:
        used.add(("record_pointers", canonical(rp.start)))
        try:
            record_tables.extend(expand_record_pointers(rom, rp))
            long_record_tables.extend(expand_long_record_pointers(rom, rp))
        except ValueError:
            cm.stops.append(Stop(canonical(rp.start), "bad_hint"))
    table_bytes.update(_keep_word_tables(rom, cm, used, list(hints.data_tables) + record_tables, 2, "data_table", cm.data_tables))
    table_bytes.update(_keep_word_tables(rom, cm, used, list(hints.long_data_tables) + long_record_tables, 3, "long_data_table", cm.long_data_tables))

    for ct in hints.code_tables:
        size = 3 if ct.long else 2
        tpc = pc_or_none(rom, ct.table)
        last = ct.stride * (ct.count - 1) + size
        if ct.count < 1 or ct.stride < 1 or tpc is None or tpc + last > len(rom):
            cm.stops.append(Stop(canonical(ct.table), "bad_hint"))
            continue
        used.add(("code_table", canonical(ct.table)))
        cm.add_table(TableUse(canonical(ct.table), ct.count, ct.stride, ct.long, ct.bank, "code"))
        table_bytes.update(range(canonical(ct.table), canonical(ct.table) + last))
        dests = []
        for i in range(ct.count):
            raw = int.from_bytes(rom[tpc + ct.stride * i:tpc + ct.stride * i + size], "little")
            dest = raw if ct.long else (ct.bank << 16) | raw
            if target(canonical(dest), canonical(ct.table), ct.m8, ct.x8):
                dests.append(canonical(dest))
        cm.code_table_spans.append((canonical(ct.table), canonical(ct.table) + last, dests))

    for split in hints.pointer_bytes:
        lo, hi = canonical(split.lo), canonical(split.hi)
        dest = split.bank << 16 | rom[snes_to_pc(hi)] << 8 | rom[snes_to_pc(lo)]
        cm.pointer_bytes.update({lo: (dest, 0), hi: (dest, 8)})
    walked = walk_tables(rom, hints.pointer_tables)
    cm.pointer_bytes.update(walked.split)
    cm.distances = walked.distances
    if hints.sound:
        cm.sound = trace_sound(rom, hints.sound[0], cm.distances)
    logged_words = [(at, 3 if bank is None else 2, bank) for at, bank in walked.sites.items()]
    logged_words += [(at, 3, None) for at in logged.longs] + [(at, 2, bank) for at, bank in logged.words.items()]
    for at, size, bank in logged_words:
        if not table_bytes.intersection(range(at, at + size)):
            cm.pointer_words[at] = bank
            table_bytes.update(range(at, at + size))

    while work or flow.waiting or unused_code:
        if not work and not flow.waiting:
            live = set(cm.instrs)
            for entry in unused_code:
                if canonical(entry.addr) not in live:
                    used.add(("unused_code", canonical(entry.addr)))
                    start(entry)
            unused_code = []
            continue
        if not work:
            for call, effects in flow.ready_calls():
                wait = flow.waiting.pop(call)
                flow.effects[call] = effects
                for effect in effects:
                    heapq.heappush(work, (wait.after, *apply(effect, wait.m8, wait.x8), wait.stack))
            continue
        addr, m8, x8, stack = heapq.heappop(work)
        while True:
            addr = canonical(addr)
            pc = pc_or_none(rom, addr)
            if pc is None:
                cm.stops.append(Stop(addr, "non_rom"))
                break
            if addr in live:
                break
            if pinned.get(addr, (m8, x8)) != (m8, x8):
                m8, x8 = pinned[addr]
                used.add(("flags", addr))
            if addr in cm.flags:
                if cm.flags[addr] != (m8, x8):
                    key = (addr, cm.flags[addr], (m8, x8))
                    if key not in seen_conflicts:
                        seen_conflicts.add(key)
                        cm.conflicts.append(Conflict(addr, cm.flags[addr], (m8, x8)))
                break
            size = instr_size(rom[pc], m8, x8)
            if addr in owner or any(addr + b in table_bytes for b in range(size)):
                if addr not in seen_overlaps:
                    seen_overlaps.add(addr)
                    cm.stops.append(Stop(addr, "overlap"))
                break
            if (addr & 0xFFFF) + size > 0x10000:
                cm.stops.append(Stop(addr, "bank_cross"))
                break
            if pc + size > len(rom):
                cm.stops.append(Stop(addr, "non_rom"))
                break
            instr = blocks.resolve(decode(rom, pc, addr, m8, x8))
            cm.instrs[addr] = instr
            for b in range(1, size):
                owner[addr + b] = addr
            cm.flags[addr] = (m8, x8)
            mn = instr.mnemonic
            next_addr = addr + size
            ends = mn in ENDS_PATH
            inline_count = 0
            callees = []

            if mn == "REP":
                if instr.operand & 0x20:
                    m8 = False
                if instr.operand & 0x10:
                    x8 = False
            elif mn == "SEP":
                if instr.operand & 0x20:
                    m8 = True
                if instr.operand & 0x10:
                    x8 = True
            elif mn == "PHP":
                stack = (*stack, (m8, x8))[-STACK_CAP:]
            elif mn == "PLP":
                if addr in plp_flags:
                    m8, x8 = plp_flags[addr]
                    stack = stack[:-1]
                    used.add(("plp_flags", addr))
                elif stack:
                    m8, x8 = stack[-1]
                    stack = stack[:-1]
                else:
                    cm.stops.append(Stop(addr, "plp_unknown"))
                    break
            elif mn in ("TCS", "TXS"):
                stack = ()
            elif mn in ("JSR", "JSL", "JMP", "JML") and instr.mode in INDIRECT_MODES:
                table = tables.get(addr)
                if table is None and auto_tables and addr not in rejected:
                    table = _guess_table(rom, instr, blocks)
                    if table is not None:
                        cm.auto_tables.append(table)
                        table_bytes.update(range(table.table, table.table + 2 * table.count))
                if table is None and addr in ram_jumps:
                    used.add(("ram_jump", addr))
                elif table is None:
                    cm.stops.append(Stop(addr, "indirect"))
                else:
                    tpc = pc_or_none(rom, table.table)
                    if table.count < 1 or tpc is None or tpc + 2 * table.count > len(rom):
                        cm.stops.append(Stop(addr, "bad_hint"))
                    else:
                        if not table.auto:
                            used.add(("jump_table", addr))
                        cm.add_table(TableUse(
                            canonical(table.table), table.count, 2, False, table.bank, "auto" if table.auto else "jump"
                        ))
                        for i in range(table.count):
                            ptr = int.from_bytes(rom[tpc + 2 * i:tpc + 2 * i + 2], "little")
                            if ptr == 0:
                                continue
                            dest = blocks.to_rom((table.bank << 16) | ptr)
                            if target(dest, addr, m8, x8, stack if mn in ("JMP", "JML") else ()):
                                cm.indirect_targets.setdefault(addr, []).append(dest)
                        callees = cm.indirect_targets.get(addr, [])
            elif mn in ("JSR", "JSL") and addr in stale_calls:
                used.add(("stale_call", addr))
            elif mn in ("JSR", "JSL", "JMP", "JML"):
                dest = jump_target(instr)
                ok = target(dest, addr, m8, x8, stack if mn in ("JMP", "JML") else ())
                if mn in ("JSR", "JSL") and ok:
                    callees = [dest]
                if mn in ("JSR", "JSL") and ok:
                    inline_count = inline_args.get(dest, 0)
                    if inline_count:
                        used.add(("inline_args", dest))
            elif instr.mode in ("relative", "relative_long"):
                target(canonical(instr.operand), addr, m8, x8, stack)

            pointer = pointers.get(addr)
            if pointer is not None and size == 3 and instr.mode in ("immediate_m", "immediate_x"):
                used.add(("code_pointer", addr))
                dest = blocks.to_rom((pointer.bank << 16) | instr.operand)
                cm.code_pointer_sites[addr] = dest
                target(dest, addr, pointer.m8, pointer.x8)

            data_pointer = data_pointers.get(addr)
            if data_pointer is not None and size == 3 and instr.mnemonic in POINTER_MNEMONICS and (
                instr.mode in ("immediate_m", "immediate_x") or instr.mnemonic == "PEA"
            ):
                used.add(("data_pointer", addr))
                cm.data_pointer_sites[addr] = canonical((data_pointer.bank << 16) | instr.operand)

            pair_site = pair_sites.get(addr)
            if pair_site is not None and instr.mnemonic in POINTER_MNEMONICS and instr.mode in ("immediate_m", "immediate_x") and size == (
                3 if pair_site[1] == "lo" else 2
            ):
                pair, part = pair_site
                key = canonical(pair.lo)
                pair_values[(key, part)] = (addr, instr.operand)
                lo = pair_values.get((key, "lo"))
                bank = pair_values.get((key, "bank"))
                if lo is not None and bank is not None and (key, "done") not in pair_values:
                    pair_values[(key, "done")] = True
                    used.add(("data_pointer_pairs", key))
                    dest = canonical(((bank[1] & 0x7F) << 16) | lo[1])
                    cm.data_pointer_pair_sites[lo[0]] = (dest, "lo")
                    cm.data_pointer_pair_sites[bank[0]] = (dest, "bank")

            data_half = data_half_sites.get(addr)
            if data_half is not None and size == 2 and (instr.mnemonic, instr.mode) in HALF_LOADS:
                hint, part = data_half
                key = canonical(hint.hi)
                data_half_values[(key, part)] = (addr, instr.operand)
                hi = data_half_values.get((key, "hi"))
                lo = data_half_values.get((key, "lo"))
                if hi is not None and lo is not None and (key, "done") not in data_half_values:
                    data_half_values[(key, "done")] = True
                    used.add(("data_pointer_halves", key))
                    dest = canonical(((hint.bank & 0x7F) << 16) | (hi[1] << 8) | lo[1])
                    cm.data_pointer_half_sites[hi[0]] = (dest, "hi")
                    cm.data_pointer_half_sites[lo[0]] = (dest, "lo")

            half = half_sites.get(addr)
            if half is not None and size == 2 and instr.mode == "immediate_m":
                hint, part = half
                half_values[(canonical(hint.hi), part)] = (addr, instr.operand)
                hi = half_values.get((canonical(hint.hi), "hi"))
                lo = half_values.get((canonical(hint.hi), "lo"))
                if hi is not None and lo is not None and (canonical(hint.hi), "done") not in half_values:
                    half_values[(canonical(hint.hi), "done")] = True
                    used.add(("code_pointer_halves", canonical(hint.hi)))
                    dest = blocks.to_rom((hint.bank << 16) | (hi[1] << 8) | lo[1])
                    cm.code_pointer_half_sites[hi[0]] = (dest, "hi")
                    cm.code_pointer_half_sites[lo[0]] = (dest, "lo")
                    target(dest, lo[0], hint.m8, hint.x8)

            if ends:
                break
            if (addr & 0xFFFF) + size == 0x10000:
                cm.stops.append(Stop(addr, "bank_cross"))
                break
            if inline_count:
                if (next_addr & 0xFFFF) + inline_count > 0x10000:
                    cm.stops.append(Stop(addr, "bank_cross"))
                    break
                cm.inline_data[next_addr] = inline_count
                for b in range(inline_count):
                    owner.setdefault(next_addr + b, next_addr)
                next_addr += inline_count
            if mn in ("JSR", "JSL"):
                used.update(("returns", c) for c in callees if c in returns)
                if callees:
                    flow.waiting[addr] = Waiting(callees, canonical(next_addr), m8, x8, stack)
                    break
                flow.effects[addr] = {KEPT}
            addr = next_addr
    cm.unused = set(cm.instrs) - live if live else set()
    cm.mixed_flags = [c for c in cm.conflicts if not flow.changes_decoding(c.addr, *(a != b for a, b in zip(c.first, c.second)))]
    cm.conflicts = [c for c in cm.conflicts if c not in cm.mixed_flags]
    used.update(("flags", a) for a in flow.pins_used)
    objects = _object_routines(rom, cm, hints, used)
    cm.unused_hints = _unused_hints(hints, used, cm)
    cm.reset_path = _reset_path(rom, cm)
    cm.dropping_callees = find_dropping_callees(cm)
    cm.callee_db_exit = summarize_callee_db(cm, hints)
    cm.data_bank = track_data_bank(cm, hints)
    cm.direct_page = track_direct_page(cm, hints, structs, objects)
    cm.index_regs = track_index_registers(cm, hints, structs or {})
    cm.indexed_bases = {canonical(b.at): b.symbol for b in hints.indexed_bases}
    return cm


KEEPS = "keeps"
NEVER_RETURNS = "never_returns"
ENTRY_DB = "entry"
DB_SET_CAP = 8
STACK_CAP = 16
MIRROR_BIT = 0x80


def _meet_stack(a, b):
    n = min(len(a), len(b))
    if n == 0:
        return ()
    return tuple(x if x == y else None for x, y in zip(a[-n:], b[-n:]))


def _meet(old, new):
    if old is None:
        return new
    db = old[0] if old[0] == new[0] else None
    imm = old[2] if old[2] == new[2] else None
    return db, _meet_stack(old[1], new[1]), imm


class _Flow:
    def __init__(self, instrs, meet, unused=()):
        self.instrs = instrs
        self.unused = unused
        self.source = None
        self.meet = meet
        self.states = {}
        self.work = []

    def join(self, addr, state):
        if addr not in self.instrs or (self.source in self.unused and addr not in self.unused):
            return
        merged = self.meet(self.states.get(addr), state)
        if merged != self.states.get(addr):
            self.states[addr] = merged
            self.work.append(addr)


class _Pushed(NamedTuple):
    value: object
    reg: str
    size: int
    kept: bool = False


def _unwrap(item):
    return item.value if isinstance(item, _Pushed) else item


def _push(stack, items):
    return (stack + tuple(items))[-STACK_CAP:]


def _pop(stack, count):
    return stack[:-count] if count <= len(stack) else ()


def _tag(values, reg):
    return [_Pushed(v, reg, len(values)) for v in values]


RETURN_BYTE = _Pushed(None, "return", 1)
RETURN_BYTES = {"JSR": (RETURN_BYTE,) * 2, "JSL": (RETURN_BYTE,) * 3}
PUSH_UNKNOWN = {"PHB": 1, "PEI": 2, "PER": 2}
PULL_FIXED = {"PLB": 1, "PLD": 2}
PUSH_REG = {"PHD": "D", "PHX": "X", "PHY": "Y", "PHA": "A"}
FLAG_RESET = {"SEP", "REP", "XCE", "RTI"}


def _pull_size(stack, reg, decoded):
    top = stack[-1] if stack else None
    if isinstance(top, _Pushed) and top.reg == reg and top.size != decoded and top.kept:
        run = stack[-top.size:]
        if len(run) == top.size and all(isinstance(i, _Pushed) and i.reg == reg and i.size == top.size and i.kept for i in run):
            return top.size
    return decoded


def _clear_stamps(stack):
    return tuple(i._replace(kept=False) if isinstance(i, _Pushed) else i for i in stack)


def _restore_flags(stack):
    if not stack or not isinstance(stack[-1], _Pushed) or stack[-1].reg != "P":
        return _pop(_clear_stamps(stack), 1)
    m8, x8 = stack[-1].value
    rest = list(stack[:-1])
    for i, item in enumerate(rest):
        if not isinstance(item, _Pushed) or item.reg not in ("A", "X", "Y"):
            continue
        narrow = m8 if item.reg == "A" else x8
        rest[i] = item._replace(kept=(item.size == 1) == narrow)
    return tuple(rest)


def _stack_step(instr, m8, x8, stack, imm, pushed=None):
    mn = instr.mnemonic
    if mn in FLAG_RESET:
        stack = _clear_stamps(stack)
    if pushed is not None:
        return _push(stack, _tag(pushed, PUSH_REG[mn]) if mn in PUSH_REG else pushed), None
    if mn == "PHK":
        return _push(stack, [MIRROR_BIT | (instr.addr >> 16)]), None
    if mn == "PEA":
        return _push(stack, [(instr.operand >> 8) & 0xFF, instr.operand & 0xFF]), None
    if mn == "PHP":
        return _push(stack, [_Pushed((m8, x8), "P", 1)]), None
    if mn in ("PHA", "PHX", "PHY"):
        reg = mn[2]
        wide = not (m8 if reg == "A" else x8)
        if imm is not None and imm[0] == reg and imm[2] == wide:
            value = imm[1]
            return _push(stack, _tag([value >> 8, value & 0xFF] if wide else [value], reg)), None
        return _push(stack, _tag([None] * (2 if wide else 1), reg)), None
    if mn == "PHD":
        return _push(stack, _tag([None, None], "D")), None
    if mn in PUSH_UNKNOWN:
        return _push(stack, [None] * PUSH_UNKNOWN[mn]), None
    if mn == "PLP":
        return _restore_flags(stack), None
    if mn in PULL_FIXED:
        return _pop(stack, PULL_FIXED[mn]), None
    if mn == "PLA":
        return _pop(stack, _pull_size(stack, "A", 1 if m8 else 2)), None
    if mn in ("PLX", "PLY"):
        return _pop(stack, _pull_size(stack, mn[2], 1 if x8 else 2)), None
    if mn in ("TCS", "TXS"):
        return (), None
    if mn in ("LDA", "LDX", "LDY") and instr.mode in ("immediate_m", "immediate_x"):
        return stack, (mn[2], instr.operand, instr.size == 3)
    return stack, None


def _step(instr, m8, x8, db, stack, imm):
    mn = instr.mnemonic
    pushed = [db] if mn == "PHB" else None
    if mn == "PLB":
        db = _unwrap(stack[-1]) if stack else None
        db = None if isinstance(db, tuple) else db
    elif mn in ("MVN", "MVP"):
        db = instr.operand & 0xFF
    stack, new_imm = _stack_step(instr, m8, x8, stack, imm, pushed)
    return db, stack, new_imm


def successors(cm, instr):
    mn = instr.mnemonic
    after = _return_address(cm, instr)
    if mn in ("JSR", "JSL"):
        return [(c, True) for c in call_targets(cm, instr)] + [(after, False)]
    if mn in ("JMP", "JML"):
        return [(c, False) for c in _jump_targets(cm, instr)]
    if mn in ("BRA", "BRL"):
        return [(canonical(instr.operand), False)]
    if mn in ENDS_PATH:
        return []
    if instr.mode in ("relative", "relative_long"):
        return [(canonical(instr.operand), False), (after, False)]
    return [(after, False)]


def _edge_targets(cm, instr, db):
    dests = []
    pointer = cm.code_pointer_sites.get(instr.addr)
    if pointer is not None:
        dests.append(pointer)
    if instr.mode in ("absolute", "absolute_x", "absolute_y"):
        bank = (db << 16) if db is not None else (instr.addr & 0xFF0000)
        used_at = canonical(bank | instr.operand)
    elif instr.mode in ("long", "long_x"):
        used_at = canonical(instr.operand)
    else:
        return dests
    for start, end, targets in cm.code_table_spans:
        if start <= used_at < end:
            dests.extend(targets)
    return dests


STACK_BYTES = {
    "PHB": 1, "PHK": 1, "PHP": 1, "PHD": 2, "PEA": 2, "PEI": 2, "PER": 2, "PLB": -1, "PLP": -1, "PLD": -2,
}
CALL_BYTES = {"JSR": 2, "JSL": 3}


def _in_callee(stack):
    return bool(stack) and stack[-1] == RETURN_BYTE


def _stack_change(instr, m8, x8):
    mn = instr.mnemonic
    if mn in ("PHA", "PLA", "PHX", "PLX", "PHY", "PLY"):
        size = 1 if (m8 if mn[2] == "A" else x8) else 2
        return size if mn[1] == "H" else -size
    return STACK_BYTES.get(mn, 0)


def _dropped_exits(cm, entry, drops, reads):
    depths = {}
    work = [(entry, 0)]
    found = set()
    while work:
        addr, depth = work.pop()
        if addr in depths or addr not in cm.instrs or addr in cm.reset_path:
            continue
        depths[addr] = depth
        instr = cm.instrs[addr]
        if instr.mnemonic in ("RTS", "RTL"):
            found.add(depth)
            continue
        if instr.mnemonic in ("TCS", "TXS"):
            continue
        if instr.mnemonic in CALL_BYTES:
            for callee in call_targets(cm, instr):
                reads.setdefault(callee, set()).add(entry)
                found.update(depth + CALL_BYTES[instr.mnemonic] + d for d in drops.get(callee, ()))
        after = depth + _stack_change(instr, *cm.flags[addr])
        work.extend((dest, after) for dest, is_call in successors(cm, instr) if not is_call)
    return {depth for depth in found if depth < 0}


class _Pending:
    def __init__(self, items):
        self.members = set(items)
        self.heap = sorted(self.members)

    def __bool__(self):
        return bool(self.members)

    def pop_lowest(self):
        item = heapq.heappop(self.heap)
        self.members.discard(item)
        return item

    def add(self, items):
        for item in items:
            if item not in self.members:
                self.members.add(item)
                heapq.heappush(self.heap, item)


def find_dropping_callees(cm):
    callees = _callee_set(cm)
    drops = {}
    readers = {}
    pending = _Pending(callees)
    while pending:
        callee = pending.pop_lowest()
        found = _dropped_exits(cm, callee, drops, readers) | drops.get(callee, set())
        found = {max(depth, -STACK_CAP) for depth in found}
        if found != drops.get(callee, set()):
            drops[callee] = found
            pending.add(readers.get(callee, set()) & callees)
    return set(drops)


def _merge_mirrors(values):
    ints = {v for v in values if isinstance(v, int)}
    drop = {v for v in ints if v < 0x40 and (v | MIRROR_BIT) in ints}
    return values - drop


def _apply_summary(summaries, callees, dbs):
    if not callees:
        return {None}
    out = set()
    for callee in callees:
        for value in summaries.get(callee, ()):
            if value == ENTRY_DB:
                out |= dbs
            else:
                out.add(value)
    return _merge_mirrors(out)


def _one_db(values):
    return next(iter(values)) if len(values) == 1 else None


def _classify(exits):
    exits = _merge_mirrors(exits)
    if not exits:
        return NEVER_RETURNS
    if exits == {ENTRY_DB}:
        return KEEPS
    if len(exits) == 1:
        return next(iter(exits))
    return None


def _wrap(db):
    return db if isinstance(db, frozenset) else frozenset({db})


def _meet_sets(old, new):
    if old is None:
        return new
    dbs = old[0] | new[0]
    if len(dbs) > DB_SET_CAP:
        dbs = frozenset({None})
    imm = old[2] if old[2] == new[2] else None
    return dbs, _meet_stack(old[1], new[1]), imm


def _routine_exit(cm, entry, forced, summaries, callee_set, reads=None):
    flow = _Flow(cm.instrs, _meet_sets)
    states, work, join = flow.states, flow.work, flow.join
    exits = set()

    join(entry, (frozenset({ENTRY_DB}), (), None))
    while work:
        addr = work.pop()
        instr = cm.instrs[addr]
        dbs, stack, imm = states[addr]
        if addr in forced:
            dbs = frozenset({forced[addr]})
        mn = instr.mnemonic
        if mn in ("RTS", "RTL"):
            if not _in_callee(stack):
                exits |= dbs
            continue
        if mn in ("TCS", "TXS"):
            exits.add(None)
            continue
        if mn == "PLB" and not stack:
            continue
        m8, x8 = cm.flags[addr]
        out_db, out_stack, out_imm = _step(instr, m8, x8, dbs, stack, imm)
        out_db = _wrap(out_db)
        after = _return_address(cm, instr)
        if mn in ("JSR", "JSL"):
            callees = call_targets(cm, instr)
            if reads is not None:
                reads.update(callees)
            values = _apply_summary(summaries, callees, dbs)
            for callee in cm.dropping_callees.intersection(callees):
                join(callee, (dbs, _push(stack, RETURN_BYTES[mn]), None))
            if values:
                join(after, (frozenset(values), stack, None))
        elif mn in ("JMP", "JML"):
            targets = _jump_targets(cm, instr)
            for dest in targets:
                if dest in cm.reset_path:
                    continue
                if dest in callee_set and _in_callee(stack):
                    if dest in cm.dropping_callees:
                        join(dest, (out_db, out_stack, out_imm))
                elif dest in callee_set:
                    if reads is not None:
                        reads.add(dest)
                    exits |= _apply_summary(summaries, [dest], dbs)
                else:
                    join(dest, (out_db, out_stack, out_imm))
        else:
            for dest, _ in successors(cm, instr):
                join(dest, (out_db, out_stack, out_imm))
    return exits


def summarize_callee_db(cm, hints):
    summaries = _summaries(cm, hints)
    cm.callee_db_exits = summaries
    return {c: _classify(v) for c, v in summaries.items()}


def _summaries(cm, hints):
    forced = {canonical(a): b for a, b in hints.data_banks.items()}
    callee_set = _callee_set(cm)
    kept = cm.kept_callees & callee_set
    summaries = {c: {ENTRY_DB} if c in kept else set() for c in callee_set}
    pending = _Pending(callee_set - kept)
    readers = {}
    while pending:
        callee = pending.pop_lowest()
        reads = set()
        new = summaries[callee] | _routine_exit(cm, callee, forced, summaries, callee_set, reads)
        for read in reads:
            readers.setdefault(read, set()).add(callee)
        if new != summaries[callee]:
            summaries[callee] = new
            pending.add(readers.get(callee, set()))
    return summaries


def track_data_bank(cm, hints):
    forced = {canonical(a): b for a, b in hints.data_banks.items()}
    flow = _Flow(cm.instrs, _meet, cm.unused)
    states, work, join = flow.states, flow.work, flow.join

    for addr in cm.seeds | (forced.keys() & cm.instrs.keys()):
        join(addr, (None, (), None))
    while work:
        addr = flow.source = work.pop()
        instr = cm.instrs[addr]
        db, stack, imm = states[addr]
        if addr in forced:
            db = forced[addr]
        m8, x8 = cm.flags[addr]
        out_db, out_stack, out_imm = _step(instr, m8, x8, db, stack, imm)
        for dest in _edge_targets(cm, instr, db):
            join(dest, (db, (), None))
        for dest, is_call in successors(cm, instr):
            if is_call:
                join(dest, (db, (), None))
            elif instr.mnemonic in ("JSR", "JSL"):
                values = _apply_summary(cm.callee_db_exits, call_targets(cm, instr), {db})
                join(dest, (_one_db(values) if values else db, stack, None))
            else:
                join(dest, (out_db, out_stack, out_imm))
    return {addr: forced.get(addr, states[addr][0] if addr in states else None) for addr in cm.instrs}


ENTRY_D = ("entry_d",)
ENTRY_X = ("entry_x",)
ENTRY_Y = ("entry_y",)


def _forced_direct_pages(hints):
    return {canonical(d.at): d.value if d.struct is None else d.struct for d in hints.direct_pages}


def _object_routines(rom, cm, hints, used):
    uses = {canonical(use.table): use for use in cm.tables.values()}
    found = {}
    for table in hints.object_tables:
        use = uses.get(table.table)
        if use is None:
            continue
        used.add(("object_table", table.table))
        pc = snes_to_pc(table.table)
        for i in range(use.count):
            word = int.from_bytes(rom[pc + 2 * i:pc + 2 * i + 2], "little")
            found[table.table & 0xFF0000 | word] = table.struct
    return found


def _d_bytes(d):
    if isinstance(d, int):
        return [d >> 8, d & 0xFF]
    if d is None:
        return [None, None]
    return [("d", d, "hi"), ("d", d, "lo")]


def _d_pull(stack):
    if len(stack) < 2:
        return None
    hi, lo = _unwrap(stack[-2]), _unwrap(stack[-1])
    if isinstance(hi, int) and isinstance(lo, int):
        return (hi << 8) | lo
    if isinstance(hi, tuple) and isinstance(lo, tuple) and hi[0] == lo[0] == "d" and hi[2] == "hi" and lo[2] == "lo" and hi[1] == lo[1]:
        return hi[1]
    return None


def _step_d(instr, m8, x8, d, stack, imm):
    mn = instr.mnemonic
    pushed = _d_bytes(d) if mn == "PHD" else None
    if mn == "PLD":
        d = _d_pull(stack)
    elif mn == "TCD":
        d = imm[1] if imm is not None and imm[0] == "A" and imm[2] else None
    stack, new_imm = _stack_step(instr, m8, x8, stack, imm, pushed)
    return d, stack, new_imm


def _meet_value(structs, a, b):
    if a == b:
        return a
    if isinstance(a, str) and isinstance(b, str):
        return common_struct(structs, a, b)
    if isinstance(a, str) and isinstance(b, int) and not isinstance(b, bool):
        a, b = b, a
    if isinstance(a, int) and not isinstance(a, bool) and isinstance(b, str):
        slot = slot_struct(structs, a)
        return common_struct(structs, b, slot) if slot is not None else None
    return None


def _regs_meet(structs):
    def meet(old, new):
        if old is None:
            return new
        regs = tuple(_meet_value(structs, a, b) for a, b in zip(old[0], new[0]))
        imm = old[2] if old[2] == new[2] else None
        return regs, _meet_stack(old[1], new[1]), imm

    return meet


class _DirectPageTracker:
    tracked = 1

    def __init__(self, hints, structs=None, objects=None):
        self.meet = _regs_meet(structs or {})
        self.forced = {**(objects or {}), **_forced_direct_pages(hints)}
        self.entry = (ENTRY_D,)
        self.unknown = (None,)

    def enter(self, cm, addr, regs, forced=True):
        if forced and addr in self.forced:
            return (self.forced[addr],)
        return regs

    def step(self, cm, instr, m8, x8, regs, stack, imm):
        d, stack, imm = _step_d(instr, m8, x8, regs[0], stack, imm)
        return (d,), stack, imm

    def call_entry(self, regs):
        return regs

    def after_call(self, regs, keeps):
        return (regs[0] if keeps[0] else None,)

    def after_return(self, regs, callees):
        return regs

    def learn(self, cm, summaries):
        return None

    def result(self, regs):
        return regs[0]


INDEX_FLAG_WRITERS = {"PLP", "XCE", "RTI", "MVN", "MVP"}
X_WRITERS = {"INX", "DEX", "TSX"}
Y_WRITERS = {"INY", "DEY"}


def _index_bytes(value):
    return [("ix", value, "hi"), ("ix", value, "lo")]


def _index_pull(stack, structs):
    if len(stack) < 2:
        return None
    hi, lo = _unwrap(stack[-2]), _unwrap(stack[-1])
    if isinstance(hi, int) and isinstance(lo, int):
        return slot_struct(structs, (hi << 8) | lo)
    if isinstance(hi, tuple) and isinstance(lo, tuple) and hi[0] == lo[0] == "ix" and hi[2] == "hi" and lo[2] == "lo" and hi[1] == lo[1]:
        return hi[1]
    return None


class _IndexTracker:
    tracked = 2

    def __init__(self, hints, structs):
        self.structs = structs
        self.meet = _regs_meet(structs)
        self.forced = {}
        for i in hints.index_registers:
            self.forced.setdefault(canonical(i.at), {})[i.reg] = i.struct
        self.entry = (ENTRY_X, ENTRY_Y, None, None)
        self.returned = {}
        self.unknown = (None, None, None, None)

    def enter(self, cm, addr, regs, forced=True):
        x, y, a, wide = regs
        if cm.flags[addr][1] and not wide:
            x = y = None
        forced = self.forced.get(addr) if forced else None
        if forced:
            x = forced.get("x", x)
            y = forced.get("y", y)
        return x, y, a, wide

    def _accumulator(self, instr, m8, x8, x, y, a, d):
        mn = instr.mnemonic
        wide_imm = instr.mode == "immediate_m" and instr.size == 3
        if mn == "TDC":
            found = d if isinstance(d, str) and d in self.structs else None
            if isinstance(d, int):
                found = slot_struct(self.structs, d)
            return (found, False) if found else None
        if mn in ("TXA", "TYA") and not m8 and not x8:
            source = x if mn == "TXA" else y
            return (source, False) if isinstance(source, str) else None
        if mn == "LDA" and wide_imm:
            found = slot_struct(self.structs, instr.operand)
            return (found, False) if found else None
        if mn == "CLC" and a is not None:
            return a[0], True
        if mn == "ADC" and wide_imm and a is not None and a[1]:
            struct = self.structs.get(a[0])
            if struct is not None and instr.operand in struct.strides():
                return a[0], False
        return None

    def _loaded(self, cm, instr, x8):
        if instr.mode == "immediate_x" and instr.size == 3:
            return slot_struct(self.structs, instr.operand)
        if instr.mode != "direct" or x8:
            return None
        d = cm.direct_page.get(instr.addr)
        struct = self.structs.get(d if isinstance(d, str) else slot_struct(self.structs, d))
        return struct.held_at(instr.operand) if struct is not None else None

    def step(self, cm, instr, m8, x8, regs, stack, imm):
        x, y, a, wide = regs
        mn = instr.mnemonic
        pushed = None
        if mn in ("PHX", "PHY") and not x8:
            value = x if mn == "PHX" else y
            if value is not None:
                pushed = _index_bytes(value)
        new_a = self._accumulator(instr, m8, x8, x, y, a, cm.direct_page.get(instr.addr))
        if mn in ("PLX", "PLY"):
            size = _pull_size(stack, mn[2], 1 if x8 else 2)
            pulled = None if size == 1 else _index_pull(stack, self.structs)
            if size == 2 and x8:
                wide = True
            if mn == "PLX":
                x = pulled
            else:
                y = pulled
        elif mn == "LDX":
            x = self._loaded(cm, instr, x8)
        elif mn == "LDY":
            y = self._loaded(cm, instr, x8)
        elif mn == "TAX":
            x = a[0] if a is not None else None
        elif mn == "TAY":
            y = a[0] if a is not None else None
        elif mn == "TXY":
            y = x
        elif mn == "TYX":
            x = y
        elif mn in X_WRITERS:
            x = None
        elif mn in Y_WRITERS:
            y = None
        elif mn in INDEX_FLAG_WRITERS or (mn in ("SEP", "REP") and instr.operand & 0x10):
            x = y = None
        if mn in INDEX_FLAG_WRITERS or mn in ("SEP", "REP"):
            wide = None
        if x8 and not wide:
            x = y = None
        stack, imm = _stack_step(instr, m8, x8, stack, imm, pushed)
        return (x, y, new_a, wide), stack, imm

    def call_entry(self, regs):
        return regs[0], regs[1], None, None

    def after_call(self, regs, keeps):
        return regs[0] if keeps[0] else None, regs[1] if keeps[1] else None, None, None

    def learn(self, cm, summaries):
        _find_returns(cm, self, summaries)

    def after_return(self, regs, callees):
        found = [self.returned.get(c, (None, None)) for c in callees] or [(None, None)]
        joined = found[0]
        for other in found[1:]:
            joined = tuple(_meet_value(self.structs, a, b) for a, b in zip(joined, other))
        return tuple(a if a is not None else b for a, b in zip(regs, joined)) + regs[2:]

    def result(self, regs):
        found = {r: v for r, v in (("x", regs[0]), ("y", regs[1])) if isinstance(v, str)}
        return found or None


def _keeps(summaries, callees, width):
    if not callees:
        return (False,) * width
    return tuple(all(summaries.get(c, (False,) * width)[i] for c in callees) for i in range(width))


def _routine_keeps(cm, tracker, entry, summaries, callee_set, reads):
    width = tracker.tracked
    flow = _Flow(cm.instrs, tracker.meet)
    states, work, join = flow.states, flow.work, flow.join
    keeps = (True,) * width

    join(entry, (tracker.entry, (), None))
    while work and any(keeps):
        addr = work.pop()
        instr = cm.instrs[addr]
        regs, stack, imm = states[addr]
        regs = tracker.enter(cm, addr, regs, forced=False)
        mn = instr.mnemonic
        if mn in ("RTS", "RTL"):
            if _in_callee(stack):
                continue
            keeps = tuple(k and regs[i] == tracker.entry[i] for i, k in enumerate(keeps))
            continue
        if mn in ("TCS", "TXS"):
            keeps = (False,) * width
            continue
        m8, x8 = cm.flags[addr]
        out_regs, out_stack, out_imm = tracker.step(cm, instr, m8, x8, regs, stack, imm)
        if mn in ("JSR", "JSL"):
            callees = call_targets(cm, instr)
            reads.update(callees)
            for callee in cm.dropping_callees.intersection(callees):
                join(callee, (tracker.call_entry(regs), _push(_clear_stamps(stack), RETURN_BYTES[mn]), None))
            after = _return_address(cm, instr)
            join(after, (tracker.after_call(regs, _keeps(summaries, callees, width)), _clear_stamps(stack), None))
        elif mn in ("JMP", "JML"):
            targets = _jump_targets(cm, instr)
            for dest in targets:
                if dest in cm.reset_path:
                    continue
                if dest in callee_set and _in_callee(stack):
                    if dest in cm.dropping_callees:
                        join(dest, (out_regs, out_stack, out_imm))
                elif dest in callee_set:
                    reads.add(dest)
                    kept = summaries.get(dest, (False,) * width)
                    keeps = tuple(k and kept[i] and regs[i] == tracker.entry[i] for i, k in enumerate(keeps))
                else:
                    join(dest, (out_regs, out_stack, out_imm))
        else:
            for dest, _ in successors(cm, instr):
                join(dest, (out_regs, out_stack, out_imm))
    return keeps


def _routine_returns(cm, tracker, entry, summaries, callee_set, reads):
    flow = _Flow(cm.instrs, tracker.meet)
    states, work, join = flow.states, flow.work, flow.join
    exits = {}

    join(entry, (tracker.entry, (), None))
    while work:
        addr = work.pop()
        instr = cm.instrs[addr]
        regs, stack, imm = states[addr]
        regs = tracker.enter(cm, addr, regs)
        mn = instr.mnemonic
        if mn in ("RTS", "RTL"):
            if not _in_callee(stack):
                exits[addr] = regs[:2]
            continue
        if mn in ("TCS", "TXS"):
            exits[addr] = (None, None)
            continue
        m8, x8 = cm.flags[addr]
        out_regs, out_stack, out_imm = tracker.step(cm, instr, m8, x8, regs, stack, imm)
        if mn in ("JSR", "JSL"):
            callees = call_targets(cm, instr)
            reads.update(callees)
            for callee in cm.dropping_callees.intersection(callees):
                join(callee, (tracker.call_entry(regs), _push(_clear_stamps(stack), RETURN_BYTES[mn]), None))
            after = _return_address(cm, instr)
            kept = tracker.after_call(regs, _keeps(summaries, callees, tracker.tracked))
            join(after, (tracker.after_return(kept, callees), _clear_stamps(stack), None))
        elif mn in ("JMP", "JML"):
            targets = _jump_targets(cm, instr)
            if not targets:
                exits[addr] = (None, None)
            for dest in targets:
                if dest in cm.reset_path:
                    continue
                if dest in callee_set and _in_callee(stack):
                    if dest in cm.dropping_callees:
                        join(dest, (out_regs, out_stack, out_imm))
                elif dest in callee_set:
                    reads.add(dest)
                    kept = tracker.after_call(regs, _keeps(summaries, [dest], tracker.tracked))
                    exits[addr, dest] = tracker.after_return(kept, [dest])[:2]
                else:
                    join(dest, (out_regs, out_stack, out_imm))
        else:
            for dest, _ in successors(cm, instr):
                join(dest, (out_regs, out_stack, out_imm))
    values = list(exits.values()) or [(None, None)]
    joined = values[0]
    for other in values[1:]:
        joined = tuple(_meet_value(tracker.structs, a, b) for a, b in zip(joined, other))
    return tuple(v if isinstance(v, str) else None for v in joined)


def _find_returns(cm, tracker, summaries):
    callee_set = set(summaries)
    pending = _Pending(c for c in callee_set if not all(summaries[c]))
    readers = {}
    while pending:
        callee = pending.pop_lowest()
        reads = set()
        found = _routine_returns(cm, tracker, callee, summaries, callee_set, reads)
        for read in reads:
            readers.setdefault(read, set()).add(callee)
        if found != tracker.returned.get(callee, (None, None)):
            tracker.returned[callee] = found
            pending.add(readers.get(callee, set()))


def _summarize_regs(cm, tracker):
    width = tracker.tracked
    callee_set = _callee_set(cm)
    summaries = {c: (True,) * width for c in callee_set}
    readers = {}
    pending = _Pending(callee_set - cm.kept_callees)
    while pending:
        callee = pending.pop_lowest()
        if not any(summaries[callee]):
            continue
        reads = set()
        keeps = _routine_keeps(cm, tracker, callee, summaries, callee_set, reads)
        for read in reads:
            readers.setdefault(read, set()).add(callee)
        keeps = tuple(a and b for a, b in zip(summaries[callee], keeps))
        if keeps != summaries[callee]:
            summaries[callee] = keeps
            pending.add(readers.get(callee, set()))
    return summaries


def _track_regs(cm, tracker):
    summaries = _summarize_regs(cm, tracker)
    tracker.learn(cm, summaries)
    width = tracker.tracked
    flow = _Flow(cm.instrs, tracker.meet, cm.unused)
    states, work, join = flow.states, flow.work, flow.join

    for addr in cm.seeds | (tracker.forced.keys() & cm.instrs.keys()):
        join(addr, (tracker.unknown, (), None))
    while work:
        addr = flow.source = work.pop()
        instr = cm.instrs[addr]
        regs, stack, imm = states[addr]
        regs = tracker.enter(cm, addr, regs)
        m8, x8 = cm.flags[addr]
        out_regs, out_stack, out_imm = tracker.step(cm, instr, m8, x8, regs, stack, imm)
        for dest in _edge_targets(cm, instr, cm.data_bank.get(addr)):
            join(dest, (tracker.unknown, (), None))
        for dest, is_call in successors(cm, instr):
            if is_call:
                join(dest, (tracker.call_entry(regs), (), None))
            elif instr.mnemonic in ("JSR", "JSL"):
                callees = call_targets(cm, instr)
                kept = tracker.after_call(regs, _keeps(summaries, callees, width))
                join(dest, (tracker.after_return(kept, callees), _clear_stamps(stack), None))
            else:
                join(dest, (out_regs, out_stack, out_imm))
    result = {}
    for addr in cm.instrs:
        state = states.get(addr)
        regs = tracker.enter(cm, addr, state[0] if state else tracker.unknown)
        value = tracker.result(regs)
        if value is not None:
            result[addr] = value
    return result


def track_direct_page(cm, hints, structs=None, objects=None):
    return _track_regs(cm, _DirectPageTracker(hints, structs, objects))


def track_index_registers(cm, hints, structs):
    return _track_regs(cm, _IndexTracker(hints, structs))


def _unused_hints(hints, used, cm):
    declared = {("jump_table", canonical(t.at)) for t in hints.jump_tables}
    declared |= {("code_pointer", canonical(p.at)) for p in hints.code_pointers}
    declared |= {("code_table", canonical(t.table)) for t in hints.code_tables}
    declared |= {("code_pointer_halves", canonical(h.hi)) for h in hints.code_pointer_halves}
    declared |= {("data_table", canonical(t.table)) for t in hints.data_tables}
    declared |= {("long_data_table", canonical(t.table)) for t in hints.long_data_tables}
    declared |= {("record_pointers", canonical(r.start)) for r in hints.record_pointers}
    declared |= {("data_pointer", canonical(p.at)) for p in hints.data_pointers}
    declared |= {("data_pointer_pairs", canonical(p.lo)) for p in hints.data_pointer_pairs}
    declared |= {("data_pointer_halves", canonical(h.hi)) for h in hints.data_pointer_halves}
    declared |= {("returns", canonical(a)) for a in hints.returns}
    declared |= {("unused_code", canonical(e.addr)) for e in hints.unused_code}
    declared |= {("stale_call", canonical(a)) for a in hints.stale_calls}
    declared |= {("flags", canonical(a)) for a in hints.flags}
    declared |= {("plp_flags", canonical(a)) for a in hints.plp_flags}
    declared |= {("object_table", t.table) for t in hints.object_tables}
    declared |= {("ram_jump", canonical(a)) for a in hints.ram_jumps}
    declared |= {("inline_args", canonical(a)) for a in hints.inline_args}
    for block in hints.ram_code:
        start = canonical(block.source)
        declared.add(("ram_code", start))
        if any(a in cm.instrs for a in range(start, start + block.size)):
            used.add(("ram_code", start))
    traced_sites = (
        ("direct_page", [d.at for d in hints.direct_pages]),
        ("index_register", [i.at for i in hints.index_registers]),
        ("indexed_base", [b.at for b in hints.indexed_bases]),
        ("data_bank", list(hints.data_banks)),
        ("entry", [e.addr for e in hints.entries]),
    )
    for kind, sites in traced_sites:
        for site in sites:
            addr = canonical(site)
            declared.add((kind, addr))
            if addr in cm.instrs:
                used.add((kind, addr))
    called = {jump_target(i) for i in cm.instrs.values() if i.mnemonic in ("JSR", "JSL") and i.mode not in INDIRECT_MODES}
    for a in hints.not_routines:
        declared.add(("not_routine", canonical(a)))
        if canonical(a) in called:
            used.add(("not_routine", canonical(a)))
    return sorted((kind, fmt_addr(addr)) for kind, addr in declared - used)


VECTORS = (
    ("NMI", 0xFFEA),
    ("IRQ", 0xFFEE),
    ("RESET", 0xFFFC),
    ("COP", 0xFFE4),
    ("BRK", 0xFFE6),
)


RESET_VECTOR = 0xFFFC


def _reset_path(rom, cm):
    pc = snes_to_pc(RESET_VECTOR)
    if pc + 2 > len(rom):
        return set()
    start = int.from_bytes(rom[pc:pc + 2], "little")
    seen = set()
    work = [start]
    while work:
        addr = work.pop()
        if addr in seen or addr not in cm.instrs:
            continue
        seen.add(addr)
        instr = cm.instrs[addr]
        if instr.mnemonic in ("TCS", "TXS"):
            continue
        work.extend(dest for dest, is_call in successors(cm, instr) if not is_call)
    return seen


def vector_entries(rom, blocks=RamBlocks()):
    entries = []
    skipped = []
    for name, at in VECTORS:
        pc = snes_to_pc(at)
        ptr = int.from_bytes(rom[pc:pc + 2], "little")
        dest = blocks.to_rom(ptr)
        if pc_or_none(rom, dest) is None:
            skipped.append((name, ptr))
        else:
            entries.append(Entry(dest, True, True))
    return entries, skipped


def trace_project(rom, root):
    hints = load_project_hints(root)
    entries, _ = vector_entries(rom, RamBlocks(hints.ram_code))
    return trace(rom, entries, hints, structs=load_project_structs(root))


def summarize(cm):
    reasons = {}
    for stop in cm.stops:
        reasons[stop.reason] = reasons.get(stop.reason, 0) + 1
    placed = cm.placed_instrs()
    return {
        "instructions": len(placed),
        "code_bytes": sum(i.size for i in placed.values()),
        "labels": len(cm.labels),
        "stops": reasons,
        "conflicts": len(cm.conflicts),
    }


def main():
    from tools.rom import load_rom, rom_path

    rom = load_rom(rom_path())
    root = ROOT
    _, skipped = vector_entries(rom, RamBlocks(load_project_hints(root).ram_code))
    for name, ptr in skipped:
        print(f"skipped {name} vector: ${ptr:04X} is below $8000")
    summary = summarize(trace_project(rom, root))
    print(f"instructions: {summary['instructions']}")
    print(f"code bytes: {summary['code_bytes']}")
    print(f"labels: {summary['labels']}")
    for reason in sorted(summary["stops"]):
        print(f"stops {reason}: {summary['stops'][reason]}")
    print(f"conflicts: {summary['conflicts']}")


if __name__ == "__main__":
    main()
