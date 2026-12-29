import os
import sys

if __name__ == "__main__":
    sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from tools.decode import decode
from tools.hints import Entry
from tools.rom import fmt_addr, pc_to_snes, snes_to_pc
from tools.trace import jump_target

BANK_SIZE = 0x8000
EMPTY = b"\xFF"
RAM_BANKS = (0x7E, 0x7F)
ENDS = {"RTS", "RTL", "RTI", "JMP", "JML", "BRA", "BRL"}
CALLS = {"JSR", "JSL", "JMP", "JML"}
NEVER = {"BRK", "COP", "WDM", "STP"}
FLAGS = ((True, True), (False, True), (True, False), (False, False))


def _covered(rom, cm):
    covered = bytearray(len(rom))

    def mark(addr, size):
        pc = snes_to_pc(addr)
        covered[pc:pc + size] = b"\1" * size

    for addr, instr in cm.instrs.items():
        mark(addr, instr.size)
    for table in cm.tables.values():
        mark(table.table, 2 * table.count)
    for start, end, _ in cm.code_table_spans:
        mark(start, end - start)
    return covered


def _gaps(covered):
    pc = 0
    while pc < len(covered):
        end = (pc // BANK_SIZE + 1) * BANK_SIZE
        used = covered[pc]
        stop = covered.find(0 if used else 1, pc, end)
        stop = end if stop < 0 else stop
        if not used:
            yield pc, stop
        pc = stop


def _routine(rom, cm, start, end, m8, x8):
    pc, last = start, start
    starts, inside = set(), []
    while True:
        addr = pc_to_snes(pc)
        if pc >= end:
            if addr not in cm.instrs or pc % BANK_SIZE == 0:
                return None
            break
        try:
            instr = cm.ram_blocks.resolve(decode(rom, pc, addr, m8, x8))
        except (ValueError, KeyError, IndexError):
            return None
        if instr.mnemonic in NEVER or pc + instr.size > end:
            return None
        starts.add(addr)
        if instr.mnemonic in ("REP", "SEP"):
            m8 = instr.mnemonic == "SEP" if instr.operand & 0x20 else m8
            x8 = instr.mnemonic == "SEP" if instr.operand & 0x10 else x8
        pc += instr.size
        branch = instr.mode in ("relative", "relative_long") and instr.mnemonic != "PER"
        target = None
        if branch or (instr.mnemonic in CALLS and instr.mode in ("absolute", "long")):
            target = jump_target(instr)
        if target is not None and target not in cm.instrs:
            if target & 0xFFFF < 0x8000 or target >> 16 in RAM_BANKS or not start <= snes_to_pc(target) < end:
                return None
            if branch:
                inside.append(target)
                last = max(last, snes_to_pc(target))
        if instr.mnemonic in ENDS and pc > last:
            break
    return pc if all(t in starts for t in inside) else None


def _best(rom, cm, start, end, known):
    if start not in known:
        found = (0, [])
        for m8, x8 in FLAGS:
            stop = _routine(rom, cm, start, end, m8, x8)
            if stop is None:
                continue
            size, rest = _best(rom, cm, stop, end, known) if stop < end else (0, [])
            if stop - start + size > found[0]:
                found = (stop - start + size, [Entry(pc_to_snes(start), m8, x8)] + rest)
        known[start] = found
    return known[start]


def find_unused(rom, cm):
    entries = []
    for start, end in _gaps(_covered(rom, cm)):
        if end % BANK_SIZE == 0:
            end = start + len(rom[start:end].rstrip(EMPTY))
        if not rom[start:end].strip(EMPTY):
            continue
        size, found = _best(rom, cm, start, end, {})
        if size == end - start:
            entries.extend(found)
    return entries


def format_entry(entry):
    flags = ", ".join(f"{name}: {str(value).lower()}" for name, value in (("m8", entry.m8), ("x8", entry.x8)))
    return f"- {{addr: {fmt_addr(entry.addr)}, {flags}}}"


def main():
    from tools.rom import ROOT, load_rom, rom_path
    from tools.trace import trace_project

    rom = load_rom(rom_path())
    for entry in find_unused(rom, trace_project(rom, ROOT)):
        print(format_entry(entry))
    return 0


if __name__ == "__main__":
    sys.exit(main())
