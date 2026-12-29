from collections import Counter
from dataclasses import dataclass, field

from tools import live_out as live
from tools.draft_values import (
    FALSE, TRUE, Value, as_number, carry_of_difference, carry_of_sum, combine, compare, const, has_bit, high, invert, is_minus, is_zero, low, pair, wide,
)
from tools.trace import INDIRECT_MODES, call_targets, successors

BITS = {"AL": live.A8, "AH": live.B, "X": live.X, "Y": live.Y, "C": live.C, "Z": live.Z, "N": live.N, "V": live.V}
SPACES = {"dp": live.PAGE, "db": live.BANK}
FLAGS = ("C", "Z", "N", "V")
OUTS = {"OUT_A": live.A, "OUT_A8": live.A8, "OUT_A_HIGH": live.B, "OUT_X": live.X, "OUT_Y": live.Y, "OUT_CARRY": live.C, "OUT_ZERO": live.Z, "OUT_NEGATIVE": live.N, "OUT_OVERFLOW": live.V}
HOMES = {"AL": ("a", 0, 8), "AH": ("a", 1, 8), "X": ("x", 0, 16), "Y": ("y", 0, 16), "C": ("c", 0, 1), "Z": ("z", 0, 1), "N": ("n", 0, 1), "V": ("v", 0, 1)}
BRANCHES = {"BEQ": ("Z", True), "BNE": ("Z", False), "BCS": ("C", True), "BCC": ("C", False), "BMI": ("N", True), "BPL": ("N", False), "BVS": ("V", True), "BVC": ("V", False)}
CALLS = ("JSR", "JSL")
JUMPS = ("JMP", "JML")
PASSES = 400
FLIPS = 24


class CannotDraft(Exception):
    pass


@dataclass(frozen=True)
class Place:
    space: str
    offset: int = 0
    bank: int | None = None
    site: object = None
    name: str | None = None


@dataclass
class Item:
    kind: str
    place: Place | None = None
    args: tuple = ()
    value: Value | None = None
    width: int = 0
    targets: tuple = ()
    regs: dict | None = None
    calls: tuple = ()
    site: object = None
    made: dict | None = None
    changes: set = field(default_factory=set)


@dataclass
class Block:
    name: object
    code: list
    after: list = field(default_factory=list)
    before: list = field(default_factory=list)
    items: list = field(default_factory=list)
    test: Value | None = None
    leaves: int | None = None
    out: dict | None = None
    start: dict | None = None


def mask_of(names):
    mask = 0
    for name in names:
        mask |= OUTS[name]
    return mask


def _blocks(cm, start, body, starts):
    edges = {}
    tails = {}
    for at in body:
        found = [canon for canon, is_call in successors(cm, cm.instrs[at]) if not is_call]
        instr = cm.instrs[at]
        if instr.mnemonic in JUMPS and instr.mode in INDIRECT_MODES:
            found = []
        edges[at] = [d for d in found if d in body and (d not in starts or d == start)]
        away = [d for d in found if d not in edges[at]]
        if any(d not in starts for d in away):
            raise CannotDraft("runs out of the known code")
        if away:
            tails[at] = away
    heads = {start} | {d for at in body for d in edges[at] if len(edges[at]) + len(tails.get(at, ())) > 1}
    into = {}
    for at in body:
        for d in edges[at]:
            into.setdefault(d, []).append(at)
    heads |= {d for d, found in into.items() if len(found) > 1}
    blocks = {}
    for head in heads:
        code = [head]
        while len(edges[code[-1]]) == 1 and code[-1] not in tails and edges[code[-1]][0] not in heads:
            code.append(edges[code[-1]][0])
        block = Block(head, code)
        last = code[-1]
        names = {d: d for d in edges[last]}
        for d in tails.get(last, ()):
            if len(edges[last]) + len(tails[last]) == 1:
                block.leaves = d
            else:
                names[d] = ("to", last, d)
                blocks[names[d]] = Block(names[d], [], leaves=d)
        instr = cm.instrs[last]
        if instr.mnemonic in BRANCHES:
            taken, after = [d for d, is_call in successors(cm, instr) if not is_call]
            block.after = [names[taken], names[after]] if taken != after else [names[taken]]
        else:
            block.after = list(names.values())
        blocks[head] = block
    enter = Block("enter", [], [start])
    blocks["enter"] = enter
    _link(blocks)
    for block in list(blocks.values()):
        if len(block.after) > 1:
            for i, d in enumerate(block.after):
                if len(blocks[d].before) > 1:
                    middle = Block(("edge", block.name, i), [], [d])
                    blocks[middle.name] = middle
                    block.after[i] = middle.name
    _link(blocks)
    return blocks


REBUILD = {"low": low, "high": high, "wide": wide, "pair": pair}


def _swap(value, new, done):
    if value in done:
        return done[value]
    args = tuple(_swap(arg, new, done) for arg in value.args)
    if value.op == "phi" and value.data in new:
        found = new[value.data]
        made = low(found) if value.width == 8 else found
    elif args == value.args:
        made = value
    else:
        made = REBUILD[value.op](*args) if value.op in REBUILD else Value(value.op, value.width, args, value.data)
    done[value] = made
    return made


def _holds(value, key):
    return value.op == "phi" and value.data == key or any(_holds(arg, key) for arg in value.args)


def _follow(chosen):
    for key in chosen:
        only = chosen[key]
        if not _holds(only, key):
            done = {}
            chosen = {other: _swap(value, {key: only}, done) for other, value in chosen.items()}
    return chosen


def _link(blocks):
    for block in blocks.values():
        block.before = []
    for block in blocks.values():
        for d in block.after:
            blocks[d].before.append(block.name)


class Reader:
    def __init__(self, drafter, start):
        self.d = drafter
        self.cm = drafter.cm
        self.start = start
        self.where = {}
        self.arrivals = {}
        self.blocks = _blocks(self.cm, start, drafter.body(start), drafter.starts)
        self.solve()

    def solve(self):
        order = self._order()
        chosen = {}
        flips = Counter()
        for _ in range(PASSES):
            self.where = {}
            for name in order:
                self._run(self.blocks[name], chosen)
            fresh = {}
            self.arrivals = {}
            for name in order:
                block = self.blocks[name]
                if len(block.before) < 2:
                    continue
                known = [self.blocks[b].out for b in block.before]
                if any(out is None for out in known):
                    raise CannotDraft("a block is never reached")
                if len({len(out["stack"]) for out in known}) > 1:
                    raise CannotDraft("the stack has two heights")
                code = self.blocks[name].code
                whole = bool(code) and not self.cm.flags[code[0]][0]
                if whole:
                    own = Value("phi", 16, (), (name, "A"))
                    coming = [pair(out["AH"], out["AL"]) for out in known]
                    others = {v for v in coming if v != own}
                    if len(others) == 1 and flips[name, "A"] < FLIPS:
                        fresh[name, "A"] = others.pop()
                    else:
                        self.arrivals[own] = dict(zip(block.before, coming))
                for reg in self._registers(known[0]):
                    if whole and reg in ("AL", "AH"):
                        continue
                    own = self._phi(name, reg, known[0])
                    coming = [self._get(out, reg) for out in known]
                    others = {v for v in coming if v is not None and v != own}
                    if None in coming:
                        raise CannotDraft("two kinds of value on the stack")
                    if own.op == "flags":
                        if others:
                            raise CannotDraft("two sets of flags on the stack")
                        fresh[name, reg] = own
                    elif len(others) == 1 and flips[name, reg] < FLIPS:
                        fresh[name, reg] = others.pop()
                    else:
                        joined, coming = (own.args[0], [low(v) for v in coming]) if own.op == "wide" else (own, coming)
                        self.arrivals[joined] = dict(zip(block.before, coming))
            fresh = _follow(fresh)
            if fresh == chosen:
                return
            flips.update(key for key in {*fresh, *chosen} if fresh.get(key) != chosen.get(key))
            chosen = fresh
        raise CannotDraft("its loops do not settle")

    def _order(self):
        seen, order = set(), []
        work = [("enter", iter(self.blocks["enter"].after))]
        seen.add("enter")
        while work:
            name, rest = work[-1]
            following = next((d for d in rest if d not in seen), None)
            if following is None:
                order.append(name)
                work.pop()
            else:
                seen.add(following)
                work.append((following, iter(self.blocks[following].after)))
        for name in set(self.blocks) - seen:
            del self.blocks[name]
        _link(self.blocks)
        return order[::-1]

    @staticmethod
    def _registers(state):
        return [*BITS, *range(len(state["stack"]))]

    @staticmethod
    def _get(state, reg):
        return state["stack"][reg] if isinstance(reg, int) else state[reg]

    def _phi(self, name, reg, state):
        now = self._get(state, reg)
        if now.op == "flags":
            return now
        code = self.blocks[name].code
        if reg in ("X", "Y") and code and self.cm.flags[code[0]][1]:
            return wide(Value("phi", 8, (), (name, reg)))
        return Value("phi", now.width, (), (name, reg))

    def _run(self, block, chosen):
        block.items = []
        block.test = None
        if block.name == "enter":
            state = {reg: Value("load", HOMES[reg][2], (), Place("home", HOMES[reg][1], site="enter", name=HOMES[reg][0])) for reg in BITS}
            both = Value("load", 16, (), Place("home", 0, site="enter", name="a"))
            state["AL"], state["AH"], state["stack"] = low(both), high(both), []
            for value in (both, *(state[reg] for reg in BITS)):
                self.seen(value, ("enter", 0))
        else:
            known = [self.blocks[b].out for b in block.before]
            first = next(out for out in known if out is not None)
            if len(block.before) == 1:
                state = {**first, "stack": list(first["stack"])}
            else:
                state = {reg: chosen.get((block.name, reg)) or self._phi(block.name, reg, first) for reg in BITS}
                if block.code and not self.cm.flags[block.code[0]][0]:
                    value = chosen.get((block.name, "A")) or Value("phi", 16, (), (block.name, "A"))
                    self.seen(value, (block.name, 0))
                    state["AL"], state["AH"] = low(value), high(value)
                state["stack"] = [chosen.get((block.name, i)) or self._phi(block.name, i, first) for i in range(len(first["stack"]))]
                for value in [state[reg] for reg in BITS] + state["stack"]:
                    self.seen(value, (block.name, 0))
                    if value.op == "wide":
                        self.seen(value.args[0], (block.name, 0))
        self.block, self.state = block, state
        for at in block.code:
            self.step(self.cm.instrs[at])
        if block.leaves is not None:
            self.call([block.leaves], ("leave", block.name))
            block.items.append(Item("return", regs=self._snapshot()))
        block.out = state

    def _snapshot(self):
        return {reg: self.state[reg] for reg in BITS}

    def seen(self, value, spot):
        spots = self.where.setdefault(value, [])
        if spot not in spots:
            spots.append(spot)

    def put(self, reg, value):
        self.state[reg] = value
        self.seen(value, (self.block.name, len(self.block.items)))

    def load(self, place, args, width):
        value = Value("load", width, args, place)
        if place.space == "reg":
            self.block.items.append(Item("read", place, args, value, width))
        self.seen(value, (self.block.name, len(self.block.items)))
        return value

    def store(self, place, args, value):
        self.block.items.append(Item("store", place, args, value, value.width))

    @property
    def a(self):
        return pair(self.state["AH"], self.state["AL"])

    def get_a(self, width):
        return self.state["AL"] if width == 8 else self.a

    def put_a(self, value):
        self.put("AL", low(value))
        if value.width == 16:
            self.seen(value, (self.block.name, len(self.block.items)))
            self.put("AH", high(value))

    def results(self, value):
        self.put("Z", is_zero(value))
        self.put("N", is_minus(value))

    def push(self, value):
        if value.width == 16:
            self.push(high(value))
            self.push(low(value))
        else:
            self.state["stack"].append(value)

    def pull(self, width):
        stack = self.state["stack"]
        if len(stack) < width // 8:
            raise CannotDraft("pulls what it did not push")
        if width == 8:
            return stack.pop()
        lower = stack.pop()
        return pair(stack.pop(), lower)

    def call(self, targets, site, index=None, cases=()):
        item = Item("call", targets=tuple(targets), regs=self._snapshot(), value=index, calls=tuple(cases), site=site, made={})
        self.block.items.append(item)
        item.changes = {space for space, bit in SPACES.items() if any(self.d.kills(target) & bit for target in targets)}
        kills = 0
        for target in targets:
            kills |= self.d.kills(target)
        for reg, bit in BITS.items():
            if kills & bit:
                name, offset, width = HOMES[reg]
                self.put(reg, Value("load", width, (), Place("home", offset, site=site, name=name)))
        if kills & BITS["AL"] and kills & BITS["AH"]:
            both = Value("load", 16, (), Place("home", 0, site=site, name="a"))
            self.seen(both, (self.block.name, len(self.block.items)))
            self.put("AH", high(both))
        item.made = {reg: self.state[reg] for reg, bit in BITS.items() if kills & bit}

    def operand(self, instr, width):
        mode, op, at = instr.mode, instr.operand, instr.addr
        if mode.startswith("immediate"):
            label = self.d.pointer(at) if width == 16 else None
            return Value("label", 16, (), label) if label else const(op, width)
        place, args = self.place(instr)
        if place.space == "stack":
            found = [self.state["stack"][-place.offset - i] for i in range(width // 8)]
            return found[0] if width == 8 else pair(found[1], found[0])
        return self.load(place, args, width)

    def place(self, instr):
        mode, op, at = instr.mode, instr.operand, instr.addr
        x, y = self.state["X"], self.state["Y"]
        page = self.cm.direct_page.get(at)
        db = self.cm.data_bank.get(at)
        db = db if isinstance(db, int) else None
        if mode in ("direct", "direct_x", "direct_y"):
            index = {"direct_x": (x,), "direct_y": (y,)}.get(mode, ())
            if page == 0 and not isinstance(page, str):
                return (Place("near", op, site=at, name="page"), index) if index else (Place("ram", op, site=at), ())
            return Place("obj", op, site=at), index
        if mode in ("direct_indirect", "direct_indirect_y", "direct_indirect_long", "direct_indirect_long_y"):
            size = 24 if "long" in mode else 16
            zero = page == 0 and not isinstance(page, str)
            pointer = self.load(Place("ram" if zero else "obj", op, site=(at, "pointer")), (), size)
            return Place("mem", 0, None if size == 24 else db, site=at, name="long" if size == 24 else "bank"), (pointer, y) if mode.endswith("_y") else (pointer,)
        if mode in ("absolute", "absolute_x", "absolute_y"):
            index = {"absolute_x": (x,), "absolute_y": (y,)}.get(mode, ())
            if op < 0x100 and index:
                return Place("near", op, site=at), index
            if db in (0x7E, 0x7F):
                return Place("ram", (db & 1) << 16 | op, site=at), index
            if op < 0x2000:
                return Place("ram", op, site=at), index
            if op < 0x8000:
                return Place("reg", op, site=at), index
            if db is None:
                return Place("mem", op, None, site=at, name="bank"), index
            return Place("rom", db << 16 | op, site=at), index
        if mode in ("long", "long_x"):
            index = (x,) if mode == "long_x" else ()
            bank, offset = op >> 16, op & 0xFFFF
            if bank in (0x7E, 0x7F):
                return Place("ram", op & 0x1FFFF, site=at), index
            if offset < 0x2000:
                return Place("ram", offset, site=at), index
            return Place("rom" if offset >= 0x8000 else "reg", op & 0x7FFFFF if offset >= 0x8000 else offset, site=at), index
        if mode == "stack_relative":
            if op > len(self.state["stack"]):
                raise CannotDraft("reads the stack of its caller")
            return Place("stack", op), ()
        raise CannotDraft(f"{instr.mnemonic} {mode}")

    def step(self, instr):
        mn, at = instr.mnemonic, instr.addr
        m8, x8 = self.cm.flags[at]
        m, x = 8 if m8 else 16, 8 if x8 else 16
        state = self.state
        if mn in ("LDA", "LDX", "LDY"):
            width = m if mn == "LDA" else x
            value = self.operand(instr, width)
            self.results(value)
            self.put_a(value) if mn == "LDA" else self.put(mn[2], wide(value))
        elif mn in ("STA", "STX", "STY", "STZ"):
            width = x if mn in ("STX", "STY") else m
            value = {"STA": self.get_a(width), "STZ": const(0, width)}.get(mn) or (state[mn[2]] if width == 16 else low(state[mn[2]]))
            place, args = self.place(instr)
            if place.space == "stack":
                for i, part in enumerate((value,) if width == 8 else (low(value), high(value))):
                    state["stack"][-place.offset - i] = part
            else:
                self.store(place, args, value)
        elif mn in ("AND", "ORA", "EOR"):
            value = combine({"AND": "and", "ORA": "or", "EOR": "xor"}[mn], self.get_a(m), self.operand(instr, m))
            self.put_a(value)
            self.results(value)
        elif mn in ("ADC", "SBC"):
            self.add(self.get_a(m), self.operand(instr, m), mn == "SBC")
        elif mn in ("CMP", "CPX", "CPY"):
            width = m if mn == "CMP" else x
            left = self.get_a(m) if mn == "CMP" else state[mn[2]] if width == 16 else low(state[mn[2]])
            right = self.operand(instr, width)
            self.put("C", compare("uge", left, right))
            self.put("Z", compare("eq", left, right))
            self.put("N", is_minus(combine("sub", left, right)))
        elif mn == "BIT":
            value = self.operand(instr, m)
            self.put("Z", is_zero(combine("and", value, self.get_a(m)) if value.op != "const" else combine("and", self.get_a(m), value)))
            if not instr.mode.startswith("immediate"):
                self.put("N", is_minus(value))
                self.put("V", has_bit(value, m - 2))
        elif mn in ("TSB", "TRB"):
            place, args = self.place(instr)
            old = self.load(place, args, m)
            a = self.get_a(m)
            self.put("Z", is_zero(combine("and", old, a)))
            self.store(place, args, combine("or", old, a) if mn == "TSB" else combine("and", old, combine("xor", a, const(-1, m))))
        elif mn in ("INC", "DEC", "ASL", "LSR", "ROL", "ROR"):
            self.change(instr, mn, m)
        elif mn in ("INX", "INY", "DEX", "DEY"):
            old = state[mn[2]] if x == 16 else low(state[mn[2]])
            value = combine("add" if mn[:2] == "IN" else "sub", old, const(1, x))
            self.seen(value, (self.block.name, len(self.block.items)))
            self.put(mn[2], wide(value))
            self.results(value)
        elif mn in ("TAX", "TAY"):
            value = self.a if x == 16 else state["AL"]
            self.put(mn[2], wide(value))
            self.results(value)
        elif mn in ("TXA", "TYA"):
            value = state[mn[1]] if m == 16 else low(state[mn[1]])
            self.put_a(value)
            self.results(value)
        elif mn in ("TXY", "TYX"):
            value = state[mn[1]]
            self.put(mn[2], value)
            self.results(value if x == 16 else low(value))
        elif mn == "XBA":
            state["AL"], state["AH"] = state["AH"], state["AL"]
            self.results(state["AL"])
        elif mn in ("CLC", "SEC"):
            state["C"] = TRUE if mn == "SEC" else FALSE
        elif mn == "CLV":
            state["V"] = FALSE
        elif mn in ("REP", "SEP"):
            for flag, bit in (("C", 1), ("Z", 2), ("V", 0x40), ("N", 0x80)):
                if instr.operand & bit:
                    state[flag] = TRUE if mn == "SEP" else FALSE
            if mn == "SEP" and instr.operand & 0x10:
                for reg in "XY":
                    self.put(reg, wide(low(state[reg])))
        elif mn in ("PHA", "PHX", "PHY"):
            self.push(self.get_a(m) if mn == "PHA" else state[mn[2]] if x == 16 else low(state[mn[2]]))
        elif mn in ("PLA", "PLX", "PLY"):
            value = self.pull(m if mn == "PLA" else x)
            if value.op == "flags":
                raise CannotDraft("reads the pushed flags")
            self.put_a(value) if mn == "PLA" else self.put(mn[2], wide(value))
            self.results(value)
        elif mn == "PHP":
            state["stack"].append(Value("flags", 8, tuple(state[flag] for flag in FLAGS)))
        elif mn == "PLP":
            value = self.pull(8)
            if value.op != "flags":
                raise CannotDraft("pulls flags from a number")
            for flag, now in zip(FLAGS, value.args):
                self.put(flag, now)
        elif mn == "PHK":
            self.push(const(at >> 16, 8))
        elif mn == "PEA":
            self.push(const(instr.operand, 16))
        elif mn == "PEI":
            page = self.cm.direct_page.get(at)
            self.push(self.load(Place("ram" if page == 0 else "obj", instr.operand, site=at), (), 16))
        elif mn == "PHB":
            self.push(self.load(Place("db", site=at), (), 8))
        elif mn == "PHD":
            self.push(self.load(Place("dp", site=at), (), 16))
        elif mn == "PLB":
            value = self.pull(8)
            self.store(Place("db"), (), value)
            self.results(value)
        elif mn == "PLD":
            value = self.pull(16)
            self.store(Place("dp"), (), value)
            self.results(value)
        elif mn == "TCD":
            self.store(Place("dp"), (), self.a)
            self.results(self.a)
        elif mn == "TDC":
            value = self.load(Place("dp", site=at), (), 16)
            self.put_a(value)
            self.results(value)
        elif mn in ("MVN", "MVP"):
            self.copy(instr)
        elif mn in CALLS:
            self.jump(instr)
        elif mn in JUMPS:
            if instr.mode in INDIRECT_MODES:
                self.jump(instr)
                self.block.items.append(Item("return", regs=self._snapshot()))
        elif mn in BRANCHES:
            flag, wanted = BRANCHES[mn]
            if len(self.block.after) > 1:
                self.block.test = state[flag] if wanted else invert(state[flag])
        elif mn in ("RTS", "RTL"):
            if state["stack"]:
                raise CannotDraft("returns with something on the stack")
            self.block.items.append(Item("return", regs=self._snapshot()))
        elif mn not in ("NOP", "BRA", "BRL"):
            raise CannotDraft(mn)

    def jump(self, instr):
        targets = call_targets(self.cm, instr)
        if instr.mode == "absolute_x_indirect":
            cases = self.d.cases(instr, targets)
            self.call(sorted(set(cases.values())), instr.addr, self.state["X"], cases.items())
        elif instr.mode in INDIRECT_MODES or not targets:
            raise CannotDraft("jumps through a pointer")
        else:
            self.call(targets, instr.addr)

    def add(self, a, b, subtract):
        width, carry = a.width, self.state["C"]
        if subtract:
            value = combine("sub", a, b)
            if carry != TRUE:
                value = combine("sub", value, as_number(invert(carry), width))
            after = carry_of_difference(a, b, carry)
        else:
            value = combine("add", a, b)
            if carry != FALSE:
                value = combine("add", value, as_number(carry, width))
            after = carry_of_sum(a, b, carry)
        other = b if not subtract else combine("xor", b, const(-1, width))
        self.put_a(value)
        self.results(value)
        self.put("C", after)
        self.put("V", has_bit(combine("and", combine("xor", a, value), combine("xor", other, value)), width - 1))

    def change(self, instr, mn, m):
        on_a = instr.mode == "accumulator"
        place, args = (None, ()) if on_a else self.place(instr)
        old = self.get_a(m) if on_a else self.load(place, args, m)
        one = const(1, m)
        if mn in ("INC", "DEC"):
            value = combine("add" if mn == "INC" else "sub", old, one)
        elif mn in ("ASL", "ROL"):
            value = combine("shl", old, one)
            if mn == "ROL":
                value = combine("or", value, as_number(self.state["C"], m))
        else:
            value = combine("shr", old, one)
            if mn == "ROR":
                value = combine("or", value, combine("shl", as_number(self.state["C"], m), const(m - 1, m)))
        if mn in ("ASL", "ROL"):
            self.put("C", is_minus(old))
        elif mn in ("LSR", "ROR"):
            self.put("C", has_bit(old, 0))
        self.seen(value, (self.block.name, len(self.block.items)))
        if on_a:
            self.put_a(value)
        else:
            self.store(place, args, value)
        self.results(value)

    def copy(self, instr):
        if instr.mnemonic == "MVP":
            raise CannotDraft("MVP")
        target, source = instr.operand & 0xFF, instr.operand >> 8
        count, x, y = combine("add", self.a, const(1, 16)), self.state["X"], self.state["Y"]
        self.block.items.append(Item("copy", args=(y, x, count), targets=(target, source)))
        self.put_a(const(0xFFFF, 16))
        self.put("X", combine("add", x, count))
        self.put("Y", combine("add", y, count))
        self.store(Place("db"), (), const(target, 8))
