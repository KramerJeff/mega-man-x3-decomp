import re
from dataclasses import dataclass, field

from tools.spc_decode import spc_decode

_TOKEN = re.compile(r"\{([a-z])\}")
_STOPS = {"bra", "jmp", "ret", "reti", "brk", "stop", "sleep"}


@dataclass
class SpcMap:
    instrs: dict = field(default_factory=dict)
    labels: set = field(default_factory=set)
    raw_branches: int = 0
    tables: dict = field(default_factory=dict)

    @property
    def code_bytes(self):
        return sum(i.size for i in self.instrs.values())


def _target(instr):
    kinds = _TOKEN.findall(instr.mode)
    if "r" in kinds:
        return instr.operands[-1]
    if instr.mnemonic in ("call", "jmp") and instr.mode == "{a}":
        return instr.operands[0]
    return None


def spc_trace(block_bytes, aram, entries, code_tables=()):
    end = aram + len(block_bytes)
    result = SpcMap()
    covered = {}
    table_cover = set()
    pending = list(entries)
    for table, count in code_tables:
        words = []
        for i in range(count):
            at = table + 2 * i
            if not (aram <= at and at + 2 <= end):
                raise ValueError(f"code table at ${table:04X} runs outside the block")
            pos = at - aram
            words.append(int.from_bytes(block_bytes[pos:pos + 2], "little"))
            table_cover.update((at, at + 1))
        result.tables[table] = words
        for word in words:
            if not aram <= word < end:
                raise ValueError(f"code table at ${table:04X} points outside the block: ${word:04X}")
        pending.extend(words)
    result.labels.update(pending)
    while pending:
        addr = pending.pop()
        while True:
            if addr in result.instrs:
                break
            if addr >= end:
                result.raw_branches += 1
                break
            if addr < aram:
                raise ValueError(f"entry ${addr:04X} is below the block")
            instr = spc_decode(block_bytes, addr - aram, addr)
            span = range(addr, addr + instr.size)
            for b in span:
                if b in covered or b in table_cover:
                    raise ValueError(f"instruction at ${addr:04X} overlaps another at ${b:04X}")
            for b in span:
                covered[b] = addr
            result.instrs[addr] = instr
            target = _target(instr)
            if target is not None:
                if aram <= target < end:
                    result.labels.add(target)
                    pending.append(target)
                else:
                    result.raw_branches += 1
            if instr.mnemonic in _STOPS:
                break
            addr += instr.size
    for addr in result.labels:
        if addr in covered and covered[addr] != addr:
            raise ValueError(f"label ${addr:04X} falls inside the instruction at ${covered[addr]:04X}")
    return result
