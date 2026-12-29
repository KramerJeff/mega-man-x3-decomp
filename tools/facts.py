from dataclasses import dataclass, field
from typing import NamedTuple


@dataclass
class Op:
    m8: set
    x8: set
    dbs: set
    dps: set
    x_min: int
    x_max: int
    y_min: int
    y_max: int

    def add(self, other):
        self.m8 |= other.m8
        self.x8 |= other.x8
        self.dbs |= other.dbs
        self.dps |= other.dps
        self.x_min = min(self.x_min, other.x_min)
        self.x_max = max(self.x_max, other.x_max)
        self.y_min = min(self.y_min, other.y_min)
        self.y_max = max(self.y_max, other.y_max)


class Pointer(NamedTuple):
    kind: str
    low: tuple
    high: tuple
    bank: tuple
    user: int
    target: int


@dataclass
class Facts:
    ops: dict = field(default_factory=dict)
    reads: dict = field(default_factory=dict)
    dma: dict = field(default_factory=dict)
    jumps: set = field(default_factory=set)
    cx4_code: set = field(default_factory=set)
    cx4_reads: set = field(default_factory=set)
    pointers: set = field(default_factory=set)

    def add_op(self, address, op):
        if address in self.ops:
            self.ops[address].add(op)
        else:
            self.ops[address] = op

    def add(self, other):
        for address, op in other.ops.items():
            self.add_op(address, op)
        for mine, theirs in ((self.reads, other.reads), (self.dma, other.dma)):
            for address, values in theirs.items():
                mine.setdefault(address, set()).update(values)
        self.jumps |= other.jumps
        self.cx4_code |= other.cx4_code
        self.cx4_reads |= other.cx4_reads
        self.pointers |= other.pointers


def _values(text):
    return {int(value, 16) for value in text.split(";")}


def _leaves(text):
    return () if text == "-" else tuple(int(value, 16) for value in text.split(";"))


def _pointer(parts):
    return Pointer(parts[0], *map(_leaves, parts[1:4]), int(parts[4], 16), int(parts[5], 16))


def read_pointers(path):
    with open(path, encoding="ascii") as file:
        return {_pointer(line.split()[1:]) for line in file if line.startswith("ptr ")}


def _span(parts):
    start = int(parts[0], 16)
    return range(start, start + int(parts[1]))


def read_facts(path):
    facts = Facts()
    with open(path, encoding="ascii") as file:
        for line in file:
            kind, *parts = line.split()
            if kind == "op":
                ends = [int(value, 16) for value in parts[5:9]]
                facts.add_op(int(parts[0], 16), Op(*(_values(part) for part in parts[1:5]), *ends))
            elif kind == "read":
                for address in _span(parts):
                    facts.reads.setdefault(address, set()).add(int(parts[2], 16))
            elif kind == "dma":
                facts.dma.setdefault(int(parts[0], 16), set()).add((int(parts[1]), int(parts[2], 16)))
            elif kind == "jump":
                facts.jumps.add((int(parts[0], 16), int(parts[1], 16)))
            elif kind == "ptr":
                facts.pointers.add(_pointer(parts))
            elif kind == "cx4code":
                facts.cx4_code.update(_span(parts))
            elif kind == "cx4read":
                facts.cx4_reads.update(_span(parts))
            else:
                raise ValueError(f"unknown line {line!r}")
    return facts
