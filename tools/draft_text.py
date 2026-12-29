import re
from collections import Counter
from dataclasses import dataclass, field

from tools.draft_flow import BITS, HOMES, OUTS, CannotDraft, Item, Place
from tools.draft_values import Printer, Value, const, invert, is_const, number_text, pair

RAM_OBJECTS = range(0x9D8, 0x1E20)
KEPT_BY_CALLS = {"dp", "db", "rom", "var"}
HEAVY = 4
ROUNDS = 200
RESERVED = {"leaving", "g", "register", "short", "long", "int", "char", "float", "double", "signed", "unsigned", "default", "switch", "case", "break", "continue", "return", "static", "auto", "random", "page"}


class NeedsName(Exception):
    def __init__(self, value):
        self.value = value


def overlap(a, wa, b, wb):
    return a < b + max(wb, 8) // 8 and b < a + max(wa, 8) // 8


def clashes(place, args, width, item):
    if place.space in ("rom", "nothing"):
        return False
    if item.kind == "call" and place.space in ("dp", "db"):
        return place.space in item.changes
    if item.kind in ("call", "copy"):
        return place.space not in KEPT_BY_CALLS
    if item.kind != "store":
        return False
    other, wide_other = item.place, item.width
    if place.space in ("home", "var", "dp", "db") or other.space in ("home", "var", "dp", "db"):
        if other.space == "dp":
            return place.space in ("obj", "dp")
        if other.space == "db":
            return place.space in ("near", "db") or place.space == "mem" and place.name == "bank"
        return place.space == other.space and place.name == other.name and overlap(place.offset, width, other.offset, wide_other)
    if other.space == "reg" or place.space == "reg":
        return place.space == other.space
    if other.space == "mem" or place.space == "mem":
        return True
    fields = ("obj", "near")
    if place.space in fields and other.space in fields:
        plain = place.space == other.space == "obj" and (args or item.args)
        return bool(plain) or overlap(place.offset, width, other.offset, wide_other)
    if place.space == other.space == "ram":
        if args or item.args:
            first, second = sorted(((place.offset, bool(args), width), (other.offset, bool(item.args), wide_other)), key=lambda one: one[0])
            return first[1] and second[0] - first[0] < 0x400 or overlap(place.offset, width, other.offset, wide_other)
        return overlap(place.offset, width, other.offset, wide_other)
    ram, has_index = (place, args) if place.space == "ram" else (other, item.args)
    return bool(has_index) or ram.offset in RAM_OBJECTS


@dataclass
class Line:
    text: str
    sets: str | None = None
    kind: str = ""


@dataclass
class If:
    test: Value
    text: dict
    then: list
    other: list


@dataclass
class Loop:
    body: list
    head: str = "for (;;) {"
    tail: str = "}"


@dataclass
class Node:
    lines: list
    after: list
    test: object = None
    ends: bool = False


class Plain(Printer):
    def __init__(self, page, site, making=None):
        self.page, self.site, self.making = page, site, making
        super().__init__(self.find)

    def text(self, value, exact=True, inner=False):
        try:
            return super().text(value, exact, inner)
        except NeedsName as need:
            if value != self.making and value in self.page.where and value.width > 1 and value.op not in ("load", "phi"):
                raise NeedsName(value) from None
            raise need

    def shows(self, value):
        try:
            return self.text(value)
        except NeedsName:
            return None

    def find(self, value, exact):
        page = self.page
        name = page.names.get(value)
        if name and page.still_named(value, name, self.site):
            return name
        if value.op == "label":
            return f"(uint16_t){value.data}" if " " not in value.data else f"(uint16_t)({value.data})"
        if value.op == "low" and value.args[0].op == "label":
            return f"(uint8_t){value.args[0].data}" if " " not in value.args[0].data else f"(uint8_t)({value.args[0].data})"
        if value.op == "high" and value.args[0].op == "load" and value.args[0].data.space not in ("reg", "home", "dp"):
            inside = value.args[0]
            place = inside.data
            if inside not in page.names:
                return self.find(Value("load", 8, inside.args, Place(place.space, place.offset + 1, place.bank, place.site, place.name)), exact)
        if value.op == "phi":
            other = page.kept_elsewhere(value, self.site, self)
            if other:
                return other
            raise NeedsName(value)
        if value.op == "load":
            at = page.where.get(value, [None])[0] or page.by_site.get(value.data.site)
            if value.data.space == "reg":
                if page.can_read_late(value, self.site):
                    return page.show(value, self)
                raise NeedsName(value)
            if at and page.reaches(at, self.site, value.data, value.args, value.width):
                return page.show(value, self)
            other = page.kept_elsewhere(value, self.site, self)
            if other:
                return other
            whole = next((v for v in page.names if v.op == "load" and v.data == value.data and v.width > value.width), None)
            if whole:
                return self.text(Value("low", 8, (whole,)), exact, True)
            raise NeedsName(value)
        if value.op in ("const", "low", "high", "wide"):
            return None
        if page.weight(value) > 1:
            other = page.kept_elsewhere(value, self.site, self)
            if other:
                return other
        if value in page.heavy and value in page.where and value.width > 1 and self.site not in page.where[value] and value not in page.names:
            raise NeedsName(value)
        return None


def depth(value):
    return 1 + max((depth(part) for part in value.args), default=0)


def mentions(value, part, except_in=None):
    if value == except_in:
        return False
    return value == part or any(mentions(a, part, except_in) for a in value.args)


class Page:
    def __init__(self, reader, drafter):
        self.reader, self.d = reader, drafter
        self.blocks = reader.blocks
        self.where = dict(reader.where)
        whole = {(v.data, v.args): spots for v, spots in self.where.items() if v.op == "load" and v.width == 16}
        for value in self.where:
            if value.op == "load" and value.width == 8 and (value.data, value.args) in whole:
                self.where[value] = whole[value.data, value.args]
        self.arrivals = reader.arrivals
        self.names = {}
        self.spots = {}
        self.taken = set(RESERVED)
        self.hand_over()
        self.wanted()
        self.by_site = {value.data.site: at[0] for value, at in self.where.items() if value.op == "load"}
        self.kept = {}
        for name, block in self.blocks.items():
            for k, item in enumerate(block.items):
                if item.kind == "store" and item.value.op != "const":
                    self.kept.setdefault(item.value, []).append((name, k, item))
        self.uses = Counter()
        for value in self.all_uses():
            self.count(value)
        self.heavy = {value for value, times in self.uses.items() if times > 1 and self.weight(value) >= HEAVY}
        self.memory = {}

    def weight(self, value):
        if value.op in ("low", "wide", "high"):
            return self.weight(value.args[0])
        if value.op == "load":
            return 1 + sum(self.weight(a) for a in value.args if a.op != "const")
        return 1 + sum(self.weight(a) for a in value.args) if value.args else 1

    def count(self, value):
        self.uses[value] += 1
        if self.uses[value] == 1:
            for part in value.args:
                self.count(part)

    def all_uses(self):
        for block in self.blocks.values():
            for item in block.items:
                yield from item.args
                if item.value is not None and item.kind != "read":
                    yield item.value
            if block.test is not None:
                yield block.test

    def hand_over(self):
        inside = {}
        order = list(self.blocks)
        out = {}
        entry = {reg: self.blocks["enter"].out[reg] for reg in BITS}
        for _ in range(len(order) * 2 + 4):
            before = dict(out)
            for name in order:
                block = self.blocks[name]
                if name == "enter":
                    out[name] = dict(entry)
                    continue
                held = {}
                known = {b: out[b] for b in block.before if b in out}
                for reg in BITS:
                    values = {b: held_there.get(reg) for b, held_there in known.items()}
                    first = next(iter(values.values()), None)
                    if all(v == first for v in values.values()):
                        held[reg] = first
                    else:
                        joined = next((phi for phi, coming in self.arrivals.items() if phi.data == (name, reg) and all(coming.get(b) == v for b, v in values.items())), None)
                        held[reg] = joined
                inside[name] = held
                out[name] = self._through(block, dict(held), None)
            if out == before:
                break
        else:
            raise CannotDraft("what the registers hold does not settle")
        for name, block in self.blocks.items():
            made = []
            moved = {}
            if name != "enter":
                self._through(block, dict(inside[name]), (made, moved))
                block.items = made
                for value, spots in list(self.where.items()):
                    self.where[value] = [(home, moved.get(k, len(made))) if home == name else (home, k) for home, k in spots]

    def _through(self, block, held, making):
        for k, item in enumerate(block.items):
            if making is not None:
                making[1][k] = len(making[0])
            if item.kind == "call":
                self._set(self.d.given(self.reader.start, item), item.regs, held, making)
            elif item.kind == "return":
                self._set(self.d.outs(self.reader.start), item.regs, held, making)
            if making is not None and item.kind != "return":
                making[0].append(item)
            if item.kind == "call":
                kills = outs = 0
                for target in item.targets:
                    kills |= self.d.kills(target)
                    outs |= self.d.outs(target)
                for reg, bit in BITS.items():
                    if kills & bit:
                        held[reg] = item.made.get(reg) if outs & bit else None
        return held

    @staticmethod
    def _set(bits, regs, held, making):
        def put(name, offset, value):
            if making is not None:
                making[0].append(Item("store", Place("home", offset, name=name), (), value, value.width))

        a_low, a_high = bits & BITS["AL"] and held["AL"] != regs["AL"], bits & BITS["AH"] and held["AH"] != regs["AH"]
        if a_high:
            put("a", 0, pair(regs["AH"], regs["AL"]))
            held["AL"], held["AH"] = regs["AL"], regs["AH"]
        elif a_low:
            put("a", 0, regs["AL"])
            held["AL"] = regs["AL"]
        for reg in ("X", "Y", "C", "Z", "N", "V"):
            if bits & BITS[reg] and held[reg] != regs[reg]:
                put(HOMES[reg][0], 0, regs[reg])
                held[reg] = regs[reg]

    def wanted(self):
        phis = set()
        work = list(self.all_uses())
        seen = set()
        while work:
            value = work.pop()
            if value in seen:
                continue
            seen.add(value)
            work.extend(value.args)
            if value.op == "phi":
                if value not in self.arrivals:
                    raise CannotDraft("a joined value has no source")
                phis.add(value)
                work.extend(self.arrivals[value].values())
        self.phis = sorted(phis, key=lambda phi: str(phi.data))
        for phi in self.phis:
            self.names[phi] = self.new_name(phi)
            self.spots[phi] = [(phi.data[0], 0)]
        for phi in self.phis:
            for before, value in self.arrivals[phi].items():
                if value != phi:
                    self.blocks[self.early(before, phi, value)].items.append(Item("store", Place("var", name=self.names[phi]), (), value, phi.width))

    def early(self, name, phi, value):
        if not (isinstance(name, tuple) and name[0] == "edge"):
            return name
        source = self.blocks[name].before[0]
        test = self.blocks[source].test
        if test is None or not mentions(value, phi) or mentions(test, phi, value):
            return name
        seen, work = {phi.data[0]}, [d for d in self.blocks[source].after if d != name]
        while work:
            one = work.pop()
            if one in seen:
                continue
            seen.add(one)
            block = self.blocks[one]
            found = [v for item in block.items for v in (*item.args, *([item.value] if item.value is not None else ()))]
            found += [block.test] if block.test is not None else []
            found += [coming[one] for other, coming in self.arrivals.items() if one in coming and other in self.phis]
            if any(mentions(v, phi, value) for v in found):
                return name
            work += block.after
        return source

    def new_name(self, value):
        base = self.d.word_for(value)
        name, i = base, 2
        while name in self.taken:
            name, i = f"{base}_{i}", i + 1
        self.taken.add(name)
        return name

    def reaches(self, start, site, place, args, width):
        key = (start, site, place, args, width)
        if key not in self.memory:
            self.memory[key] = self._reaches(start, site, place, args, width)
        return self.memory[key]

    def still_named(self, value, name, site):
        key = (value, name, site)
        if key not in self.memory:
            self.memory[key] = self._still_named(self.spots.get(value, ()), self.sources(value), Place("var", name=name), site)
        return self.memory[key]

    def sources(self, value):
        found, work = set(), list(value.args)
        while work:
            part = work.pop()
            if part.op in ("load", "phi") and part in self.where:
                found.add(self.where[part][0])
            work += part.args
        return found

    def _still_named(self, spots, sources, place, site):
        seen, work = set(), [(site[0], site[1])]
        while work:
            block, last = work.pop()
            inside = [k for b, k in spots if b == block and (last is None or k <= last)]
            if inside:
                if not self._clean(block, max(inside), last, place, (), 32):
                    return False
                continue
            if block == "enter" or not self._clean(block, 0, last, place, (), 32):
                return False
            if any(b == block and (last is None or k <= last) for b, k in sources):
                return False
            for before in self.blocks[block].before:
                if before not in seen:
                    seen.add(before)
                    work.append((before, None))
        return True

    def _clean(self, name, first, last, place, args, width):
        return not any(clashes(place, args, width, item) for item in self.blocks[name].items[first:last])

    def _reaches(self, start, site, place, args, width):
        (a, i), (b, k) = start, site
        if a == b and i <= k:
            return self._clean(a, i, k, place, args, width)
        if not self._clean(b, 0, k, place, args, width) or not self._clean(a, i, None, place, args, width):
            return False
        seen = set()
        work = list(self.blocks[b].before)
        if not work:
            return False
        while work:
            name = work.pop()
            if name in seen or name == a:
                continue
            if name == "enter":
                return False
            seen.add(name)
            if not self._clean(name, 0, None, place, args, width):
                return False
            work += self.blocks[name].before
        return True

    def kept_elsewhere(self, value, site, printer):
        for name, k, item in self.kept.get(value, ()):
            place = item.place
            if (name, k) == site or place.space in ("reg", "mem", "dp", "db"):
                continue
            if self.reaches((name, k + 1), site, place, item.args, item.width):
                if place.space == "var":
                    return place.name
                if place.space == "home" and item.width == 16 and value.width == 8:
                    continue
                try:
                    return self.show(Value("load", item.width, item.args, place), printer)
                except NeedsName:
                    continue
        return None

    def can_read_late(self, value, site):
        name, k = self.where[value][0]
        return self.uses[value] == 1 and site[0] == name and site[1] == k and site[1] < len(self.blocks[name].items) + 1

    def address(self, place, args, printer):
        index = [printer.text(a, True, True) for a in args]
        if place.space == "near" and not (place.name == "page"):
            name = self.d.field(place.site, place.offset, True)
            return f"{index[0]} + {name}" if place.offset else index[0]
        if place.space == "near":
            return f"{index[0]} + {number_text(const(place.offset, 8))}" if place.offset else index[0]
        if place.space == "obj":
            name = self.d.field(place.site, place.offset, False)
        elif place.space == "ram":
            name = self.d.ram_name(place.offset)
        elif place.space == "rom":
            name = self.d.rom_name(place.offset)
        elif place.space == "reg":
            name = self.d.hardware_name(place.offset)
        elif place.space == "mem":
            parts = index if place.name == "long" else [f"(uint32_t){index[0]}", *index[1:]]
            text = " + ".join(parts)
            if place.offset:
                text += f" + {number_text(const(place.offset, 16))}"
            if place.name == "bank":
                bank = f"0x{place.bank << 16:06X}u" if place.bank is not None else "((uint32_t)g->db << 16)"
                text = f"{bank} + {text}"
            return text
        return " + ".join([name, *index])

    def show(self, value, printer):
        place, width = value.data, value.width
        if place.space == "home":
            if place.name == "a" and width == 8:
                return "high_byte(g->a)" if place.offset else "(uint8_t)g->a"
            return f"(uint8_t)g->{place.name}" if width == 8 else f"g->{place.name}"
        if place.space in ("dp", "db"):
            return "(uint8_t)g->dp" if (place.space, width) == ("dp", 8) else f"g->{place.space}"
        at = self.address(place, value.args, printer)
        name = {"obj": "obj", "ram": "ram", "near": "near", "rom": "rom", "mem": "mem", "reg": "reg_read"}[place.space]
        return f"{name}{width}(g, {at})"

    def value_text(self, site, value, exact=True):
        return Plain(self, site).text(value, exact)

    def statement(self, site, item):
        printer = Plain(self, site)
        if item.kind == "read":
            if item.value in self.names or self.uses[item.value]:
                return None
            return f"{self.show(item.value, printer)};"
        if item.kind == "copy":
            to, source, count = (printer.text(a, True) for a in item.args)
            return f"copy_bytes(g, 0x{item.targets[0]:02X}0000u + {to}, 0x{item.targets[1]:02X}0000u + {source}, {count});"
        if item.kind == "call":
            if item.value is None:
                return f"{self.d.starts[item.targets[0]]}(g);"
            width = max((i for i, _ in item.calls), default=0)
            index = item.value.args[0] if item.value.op == "wide" else item.value
            lines = [f"switch ({printer.text(index)}) {{"]
            grouped = {}
            for i, target in item.calls:
                grouped.setdefault(target, []).append(i)
            for target, numbers in sorted(grouped.items(), key=lambda one: one[1][0]):
                lines += [f"case {i}u:" if i < 10 else f"case 0x{i:02X}u:" for i in numbers]
                lines[-1] += f" {self.d.starts[target]}(g); break;"
            return "\n".join([*lines, "default: break;", "}"])
        place, value, width = item.place, item.value, item.width
        if place.space == "var":
            text = printer.text(value, value.width != width)
            return f"{place.name} = {text};" if text != place.name else None
        if place.space == "home":
            text = printer.text(value, False)
            if place.name == "a" and width == 8:
                return f"set_a8(g, {text});"
            return f"g->{place.name} = {text};" if text != f"g->{place.name}" else None
        if place.space in ("dp", "db"):
            text = printer.text(value, False)
            return f"g->{place.space} = {text};" if text != f"g->{place.space}" else None
        at = self.address(place, item.args, printer)
        name = {"obj": "obj", "ram": "ram", "near": "near", "mem": "mem"}.get(place.space)
        if place.space == "reg":
            return f"reg_write{width}(g, {at}, {printer.text(value, False)});"
        if name is None:
            raise CannotDraft("writes to ROM")
        if name in ("obj", "ram") and value.op in ("add", "sub") and is_const(value.args[1]) and value.args[1].data < 0x100:
            if printer.shows(value.args[0]) == f"{name}{width}(g, {at})":
                return f"add_{name}{width}(g, {at}, {'-' if value.op == 'sub' else ''}{value.args[1].data});"
        return f"set_{name}{width}(g, {at}, {printer.text(value, False)});"

    def write(self):
        for _ in range(ROUNDS):
            try:
                return self._write()
            except NeedsName as need:
                value = need.value
                while value.op in ("low", "high", "wide"):
                    inner = self.holder(value.args[0])
                    if inner in self.names and value in self.where:
                        break
                    if inner not in self.where and value in self.where:
                        break
                    value = inner
                if value.op == "load" and (value not in self.where or value.width == 8):
                    value = next((v for v in self.where if v.op == "load" and v.data == value.data and v.args == value.args and v.width > value.width and v not in self.names), value)
                if value not in self.where:
                    raise CannotDraft(f"a value is gone when it is needed: {value.op} {value.width} {value.data} {value in self.where} {value in self.names}") from None
                if value in self.names:
                    if value.op != "phi":
                        self.define_again(value)
                        continue
                    self.copy_of(value)
                    continue
                self.names[value] = self.new_name(value)
                self.spots[value] = self.where[value][:1]
                self.memory.clear()
        raise CannotDraft("needs too many names")

    def holder(self, value):
        if value in self.where or value.op != "load":
            return value
        return next((v for v in self.where if v.op == "load" and v.data == value.data and v.args == value.args and v.width > value.width), value)

    def define_again(self, value):
        others = [spot for spot in self.where[value] if spot not in self.spots[value]]
        missing = [spot for spot in others if not self.still_named(value, self.names[value], spot)]
        easy = next((spot for spot in missing if self.can_define(value, spot)), None)
        if easy is None:
            raise CannotDraft(f"a value is gone when it is needed: {value.op} {value.width} {value.data}")
        self.spots[value] = [*self.spots[value], easy]
        self.memory.clear()

    def can_define(self, value, spot):
        try:
            self.define(value, self.names[value], spot)
        except NeedsName:
            return False
        return True

    def copy_of(self, phi):
        if phi in getattr(self, "copied", {}):
            raise CannotDraft("a loop value is needed twice")
        self.copied = {**getattr(self, "copied", {}), phi: self.names[phi]}
        raise CannotDraft("a loop value is needed after it changed")

    def _write(self):
        defined = {}
        for value, name in self.names.items():
            if value.op != "phi":
                for spot in self.spots[value]:
                    defined.setdefault(spot, []).append((value, name))
        nodes = {}
        for name, block in self.blocks.items():
            lines = []
            ends = False
            for k in range(len(block.items) + 1):
                fresh = sorted(defined.get((name, k), ()), key=lambda one: (depth(one[0]), -one[0].width))
                for value, word in fresh:
                    lines.append(Line(f"{word} = {self.define(value, word, (name, k))};", word))
                if k < len(block.items):
                    item = block.items[k]
                    text = self.statement((name, k), item)
                    if text:
                        lines.append(Line(text, item.place.name if item.place and item.place.space == "var" else None))
            test = None
            if block.test is not None:
                site = (name, len(block.items))
                test = Test(block.test, self.value_text(site, block.test), self.value_text(site, invert(block.test)))
            nodes[name] = Node(lines, list(block.after), test, not block.after)
        return nodes

    def define(self, value, word, site):
        self.names.pop(value)
        try:
            printer = Plain(self, site, value)
            if value.op == "load" and value.data.space == "reg":
                return self.show(value, printer)
            return printer.text(value, value.width == 32)
        finally:
            self.names[value] = word


@dataclass
class Test:
    value: object
    yes: str
    no: str

    def flipped(self):
        return Test(self.value, self.no, self.yes)

    def joined(self, other, both):
        def wrap(text, sign):
            return f"({text})" if f" {sign} " in text else text

        sign, against = ("&&", "||") if both else ("||", "&&")
        return Test(None, f"{wrap(self.yes, against)} {sign} {wrap(other.yes, against)}", f"{wrap(self.no, sign)} {against} {wrap(other.no, sign)}")


COPY_LIMIT = 200


class Shaper:
    def __init__(self, nodes):
        self.nodes = nodes
        self.squeeze()
        self.copied = 0
        self.flags = {}
        self.leaving = {}

    def before(self):
        found = {name: [] for name in self.nodes}
        for name, node in self.nodes.items():
            for d in node.after:
                found[d].append(name)
        return found

    def squeeze(self):
        changed = True
        while changed:
            changed = False
            before = self.before()
            for name, node in list(self.nodes.items()):
                if name != "enter" and not node.lines and len(node.after) == 1 and node.after[0] != name and before[name]:
                    for b in before[name]:
                        self.nodes[b].after = [node.after[0] if d == name else d for d in self.nodes[b].after]
                    del self.nodes[name]
                    changed = True
                    break
                if len(node.after) == 2 and node.after[0] == node.after[1]:
                    node.after, node.test = node.after[:1], None
                    changed = True
                    break
                if len(node.after) == 2 and self.join(name, node, before):
                    changed = True
                    break

    def join(self, name, node, before):
        for side in (0, 1):
            second, other = node.after[side], node.after[1 - side]
            inside = self.nodes[second]
            if second == name or inside.lines or len(inside.after) != 2 or before[second] != [name] or other not in inside.after or second in inside.after:
                continue
            first = node.test if side == 0 else node.test.flipped()
            then = inside.after[1 - inside.after.index(other)]
            test = inside.test if inside.after[0] == then else inside.test.flipped()
            node.test = first.joined(test, True)
            node.after = [then, other]
            del self.nodes[second]
            return True
        return False

    def shape(self):
        order, seen = [], {"enter"}
        work = [("enter", iter(self.nodes["enter"].after))]
        while work:
            name, rest = work[-1]
            following = next((d for d in rest if d not in seen), None)
            if following is None:
                order.append(name)
                work.pop()
            else:
                seen.add(following)
                work.append((following, iter(self.nodes[following].after)))
        self.order = order[::-1]
        place = {name: i for i, name in enumerate(self.order)}
        before = self.before()
        above = {"enter": {"enter"}}
        for _ in range(len(self.order)):
            old = dict(above)
            for name in self.order[1:]:
                found = [above[b] for b in before[name] if b in above]
                above[name] = set.intersection(*found) | {name}
            if old == above:
                break
        self.loops = {}
        for name in self.order:
            for d in self.nodes[name].after:
                if d in above[name]:
                    inside = self.loops.setdefault(d, {d})
                    work = [name]
                    while work:
                        one = work.pop()
                        if one not in inside:
                            inside.add(one)
                            work += before[one]
                elif place[d] <= place[name]:
                    raise CannotDraft("a loop has two ways in")
        self.place = place
        return self.run("enter", None, None, frozenset())

    def meet(self, name, inside, closed):
        def after(one):
            return [d for d in self.nodes[one].after if d not in closed and (inside is None or d in inside)]

        reach = {}

        def reachable(one):
            if one not in reach:
                found, work = set(), [one]
                while work:
                    now = work.pop()
                    if now not in found:
                        found.add(now)
                        work += after(now)
                reach[one] = found
            return reach[one]

        sides = after(name)
        if len(sides) < 2:
            return None
        common = reachable(sides[0]) & reachable(sides[1])
        if not common:
            return None
        return min(common, key=lambda one: self.place[one])

    def run(self, name, stop, loop, closed):
        lines = []
        while name != stop:
            if loop and name == loop[0] and loop[3]:
                lines.append(Line("continue;", kind="jump"))
                return lines, True
            if loop and name == loop[1]:
                lines.append(Line("break;", kind="jump"))
                return lines, True
            if name in closed:
                if not loop:
                    raise CannotDraft("jumps out of two loops")
                return [*lines, Line(f"{self.flag(loop[0], name)} = true;", self.flag(loop[0], name)), Line("break;", kind="jump")], True
            if name in self.loops and not (loop and loop[0] == name):
                inside = self.loops[name]
                exits = sorted({d for one in inside for d in self.nodes[one].after if d not in inside}, key=lambda one: self.place[one])
                follow = self.choose(exits, stop)
                outer = closed | ({loop[0], loop[1]} if loop else set()) | ({stop} if stop else set())
                body, ended = self.run(name, None, (name, follow, inside, False), frozenset(outer - {follow, name}))
                flags = self.leaving.pop(name, {})
                lines += [Line(f"{flag} = false;", flag) for flag in flags.values()]
                lines.append(finish_loop(body))
                for target, flag in flags.items():
                    follow = self.fork(name, flag, target, follow)
                if follow is None:
                    return lines, True
                name = follow
                continue
            node = self.nodes[name]
            self.spend(name, node)
            lines += node.lines
            if loop and not loop[3]:
                loop = (*loop[:3], True)
            if not node.after:
                lines.append(Line("return;", kind="return"))
                return lines, True
            if len(node.after) == 1:
                name = node.after[0]
                continue
            closed_now = set(closed) | ({loop[0], loop[1]} if loop else set()) | ({stop} if stop else set())
            join = self.meet(name, None, closed_now)
            goal = join if join is not None else stop
            yes, no = node.after
            then, then_ends = self.side(yes, goal, loop, closed)
            other, other_ends = self.side(no, goal, loop, closed)
            test = node.test
            if not then and not other:
                pass
            elif then_ends and not other_ends:
                lines += [If(test.yes, None, then, []), *other]
            elif other_ends and not then_ends:
                lines += [If(test.no, None, other, []), *then]
            elif then_ends and other_ends and is_only(other, "continue;"):
                lines += [If(test.yes, None, then, []), Line("continue;", kind="jump")]
                return lines, True
            elif then_ends and other_ends and is_only(then, "continue;"):
                lines += [If(test.no, None, other, []), Line("continue;", kind="jump")]
                return lines, True
            elif then_ends and other_ends:
                if size(other) < size(then):
                    test, then, other = test.flipped(), other, then
                lines += [If(test.yes, None, then, []), *other]
                return lines, True
            elif not then:
                lines.append(If(test.no, None, other, []))
            else:
                lines.append(If(test.yes, None, then, other))
            if goal is None:
                return lines, True
            name = goal
        return lines, False

    def flag(self, head, target):
        flags = self.leaving.setdefault(head, {})
        if target not in flags:
            flags[target] = "leaving" if not self.flags else f"leaving_{len(self.flags) + 1}"
            self.flags[flags[target]] = "bool"
            OPPOSITES[flags[target]], OPPOSITES[f"!{flags[target]}"] = f"!{flags[target]}", flags[target]
        return flags[target]

    def fork(self, head, flag, target, follow):
        if follow is None:
            return target
        name = ("fork", flag)
        self.nodes[name] = Node([], [target, follow], Test(None, flag, f"!{flag}"))
        self.place[name] = max(self.place[one] for one in self.loops[head]) + 0.5
        return name

    def side(self, name, goal, loop, closed):
        return self.run(name, goal, loop, closed)

    def spend(self, name, node):
        self.used = getattr(self, "used", Counter())
        self.used[name] += 1
        if self.used[name] > 1:
            self.copied += len(node.lines) + 1
            if self.copied > COPY_LIMIT * 4:
                raise CannotDraft("its branches cross")

    def choose(self, exits, stop):
        if not exits:
            return None
        if stop in exits:
            return stop
        busy = [d for d in exits if self.nodes[d].after]
        if len(exits) == 1:
            return exits[0]
        reach = {}
        for d in exits:
            found, work = set(), [d]
            while work:
                one = work.pop()
                if one not in found:
                    found.add(one)
                    work += self.nodes[one].after
            reach[d] = found
        common = set.intersection(*reach.values())
        if common:
            return min(common, key=lambda one: self.place[one])
        return (busy or exits)[-1]


def drop_unread_lines(lines):
    while True:
        read = _read_words(lines)
        found = _without_unread(lines, read)
        if found == lines:
            return lines
        lines = found


def _read_words(lines):
    read = set()
    for one in lines:
        if isinstance(one, Line):
            read.update(re.findall(r"[a-z_]\w*", one.text.split(" = ", 1)[1] if one.sets else one.text))
        elif isinstance(one, If):
            read |= set(re.findall(r"[a-z_]\w*", one.test)) | _read_words(one.then) | _read_words(one.other)
        else:
            read |= set(re.findall(r"[a-z_]\w*", one.head + one.tail)) | _read_words(one.body)
    return read


def _without_unread(lines, read):
    kept = []
    for one in lines:
        if isinstance(one, Line) and one.sets and one.sets not in read:
            if "reg_read" in one.text:
                kept.append(Line(one.text.split(" = ", 1)[1]))
        elif isinstance(one, If):
            then, other = _without_unread(one.then, read), _without_unread(one.other, read)
            if then or other:
                kept.append(If(one.test, None, then, other) if then else If(opposite(one.test), None, other, []))
        elif isinstance(one, Loop):
            kept.append(Loop(_without_unread(one.body, read), one.head, one.tail))
        else:
            kept.append(one)
    return kept


def size(lines):
    return sum(1 + size(one.then) + size(one.other) if isinstance(one, If) else 1 + size(one.body) if isinstance(one, Loop) else 1 for one in lines)


def jumps(lines, word):
    for one in lines:
        if isinstance(one, Line) and one.text == word:
            return True
        if isinstance(one, If) and (jumps(one.then, word) or jumps(one.other, word)):
            return True
    return False


def is_only(lines, word):
    return len(lines) == 1 and isinstance(lines[0], Line) and lines[0].text == word


def drop_last(lines, word):
    if lines and isinstance(lines[-1], Line) and lines[-1].text == word:
        return drop_last(lines[:-1], word)
    if lines and isinstance(lines[-1], If):
        last = lines[-1]
        then, other = drop_last(last.then, word), drop_last(last.other, word)
        return [*lines[:-1], If(last.test, None, then, other)]
    return lines


def finish_loop(body):
    if len(body) >= 2 and isinstance(body[-1], Line) and isinstance(body[-2], If) and not body[-2].other and len(body[-2].then) == 1 and isinstance(body[-2].then[0], Line):
        inner, last = body[-2].then[0].text, body[-1].text
        if {inner, last} == {"continue;", "break;"}:
            test = body[-2].test if inner == "continue;" else opposite(body[-2].test)
            rest = body[:-2]
            if not jumps(rest, "continue;"):
                return Loop(rest, "do {", f"}} while ({test});") if rest else Loop([Line("wait_a_little(g);")], f"while ({test}) {{")
    body = drop_last(body, "continue;")
    if len(body) > 1 and isinstance(body[-1], If) and not body[-1].other and is_only(body[-1].then, "break;") and not jumps(body, "continue;"):
        return Loop(body[:-1], "do {", f"}} while ({opposite(body[-1].test)});")
    if body and isinstance(body[0], If) and not body[0].other and len(body[0].then) == 1 and isinstance(body[0].then[0], Line) and body[0].then[0].text == "break;" and len(body) > 1:
        return Loop(body[1:], f"while ({opposite(body[0].test)}) {{")
    return Loop(body)


OPPOSITES = {}


def opposite(text):
    return OPPOSITES.get(text) or f"!({text})"


def used_words(one, words):
    if isinstance(one, Line):
        return set(re.findall(r"[a-z_]\w*", one.text)) & words
    if isinstance(one, If):
        found = set(re.findall(r"[a-z_]\w*", one.test)) & words
        return found.union(*(used_words(o, words) for o in [*one.then, *one.other]))
    found = set(re.findall(r"[a-z_]\w*", one.head + one.tail)) & words
    return found.union(*(used_words(o, words) for o in one.body))


def declare(lines, kinds):
    if not kinds:
        return lines
    words = set(kinds)
    uses = [used_words(one, words) for one in lines]
    here, below = {}, {}
    for word in sorted(words):
        spots = [i for i, found in enumerate(uses) if word in found]
        if not spots:
            continue
        only = lines[spots[0]] if len(spots) == 1 else None
        if isinstance(only, If) and word not in re.findall(r"\w+", only.test) and (sum(word in used_words(o, words) for o in only.then) > 0) != (sum(word in used_words(o, words) for o in only.other) > 0):
            below.setdefault(spots[0], {})[word] = kinds[word]
        elif isinstance(only, Loop) and word not in re.findall(r"\w+", only.head + only.tail) and set_first(only.body, word):
            below.setdefault(spots[0], {})[word] = kinds[word]
        else:
            here[word] = spots[0]
    made = []
    for i, one in enumerate(lines):
        for word, spot in here.items():
            if spot == i and not (isinstance(one, Line) and one.sets == word and not re.search(rf"\b{word}\b", one.text.split(" = ", 1)[1])):
                made.append(Line(f"{kinds[word]} {word} = {'false' if kinds[word] == 'bool' else '0u'};"))
        if isinstance(one, Line) and one.sets in here and here[one.sets] == i and not re.search(rf"\b{one.sets}\b", one.text.split(" = ", 1)[1]):
            one = Line(f"{kinds[one.sets]} {one.text}")
        elif i in below:
            if isinstance(one, If):
                one = If(one.test, None, declare(one.then, {w: k for w, k in below[i].items() if any(w in used_words(o, words) for o in one.then)}), declare(one.other, {w: k for w, k in below[i].items() if any(w in used_words(o, words) for o in one.other)}))
            else:
                one = Loop(declare(one.body, below[i]), one.head, one.tail)
        made.append(one)
    return made


def set_first(lines, word):
    for one in lines:
        if word in used_words(one, {word}):
            return isinstance(one, Line) and one.sets == word and not re.search(rf"\b{word}\b", one.text.split(" = ", 1)[1])
    return False


def print_lines(lines, depth=1):
    pad = "    " * depth
    text = ""
    for one in lines:
        if isinstance(one, Line):
            text += "".join(f"{pad}{part}\n" for part in one.text.split("\n"))
        elif isinstance(one, If):
            text += f"{pad}if ({one.test}) {{\n{print_lines(one.then, depth + 1)}{pad}}}"
            if len(one.other) == 1 and isinstance(one.other[0], If):
                text += " else " + print_lines(one.other, depth).lstrip()
            elif one.other:
                text += f" else {{\n{print_lines(one.other, depth + 1)}{pad}}}\n"
            else:
                text += "\n"
        else:
            text += f"{pad}{one.head}\n{print_lines(one.body, depth + 1)}{pad}{one.tail}\n"
    return text
