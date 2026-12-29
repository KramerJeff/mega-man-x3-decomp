import sys
from itertools import product

from tools.facts import Facts, read_facts
from tools.hints import JumpTable
from tools.rom import fmt_addr, is_rom_address, load_rom, rom_path, snes_to_pc

INDEXED_JUMPS = (0x7C, 0xFC)


def _word(rom, addr):
    pc = snes_to_pc(addr)
    return int.from_bytes(rom[pc:pc + 2], "little")


def _count(rom, table, barriers, holes):
    bank = table & 0xFF0000
    limit = min((b for b in barriers if b > table), default=bank + 0x10000)
    at = end = table
    while at + 2 <= min(limit, bank + 0x10000):
        target = _word(rom, at)
        at += 2
        if target == 0 and holes:
            continue
        if target < 0x8000:
            break
        if bank | target >= at:
            limit = min(limit, bank | target)
        end = at
    return (end - table) // 2


def find_tables(rom, facts):
    sites = {}
    for at, target in facts.jumps:
        same_bank = at >> 16 == target >> 16
        if same_bank and is_rom_address(at) and rom[snes_to_pc(at)] in INDEXED_JUMPS and _word(rom, at + 1) >= 0x8000:
            sites.setdefault(at, set()).add(target)
    starts = {at: at & 0xFF0000 | _word(rom, at + 1) for at in sites}
    code = {a for a in facts.ops if is_rom_address(a)}
    tables = set(starts.values())
    found = []
    for at in sorted(sites):
        table = starts[at]
        if table == at + 3:
            continue
        for barriers, holes in product((code | tables, code), (False, True)):
            count = _count(rom, table, barriers, holes)
            missing = sites[at] - {at & 0xFF0000 | _word(rom, table + 2 * i) for i in range(count)}
            if not missing:
                break
        if missing:
            raise ValueError(f"jump at {fmt_addr(at)}: {fmt_addr(min(missing))} is not in the {count} entries at {fmt_addr(table)}")
        found.append(JumpTable(at, table, count, at >> 16))
    return found


def write_tables(path, tables):
    with open(path, "w", encoding="utf-8", newline="\n") as file:
        file.write("jump_tables:\n")
        for t in tables:
            file.write(f"- {{at: {fmt_addr(t.at)}, table: {fmt_addr(t.table)}, count: {t.count}, bank: 0x{t.bank:02X}}}\n")


def main(argv):
    facts = Facts()
    for path in argv[1:]:
        facts.add(read_facts(path))
    write_tables(argv[0], find_tables(load_rom(rom_path()), facts))


if __name__ == "__main__":
    main(sys.argv[1:])
