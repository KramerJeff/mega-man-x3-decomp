import argparse
import re
import sys
from bisect import bisect_right
from multiprocessing import Pool

from tools.draft_flow import CannotDraft, Place, Reader, mask_of
from tools.draft_text import OPPOSITES, Line, Page, Shaper, declare, drop_last, drop_unread_lines, print_lines
from tools.draft_values import const, number_text
from tools.hardware import HARDWARE
from tools.emit import direct_operand, index_operand
from tools.live_out import live_registers, written_registers
from tools.port import PORT, find_ported
from tools.port_project import LEAKS, ROOT, load_leaks, load_project, swaps_stacks
from tools.rom import load_rom, rom_path, snes_to_pc
from tools.structs import load_project_structs
from tools.trace import successors, trace_project

KINDS = {1: "bool", 8: "uint8_t", 16: "uint16_t", 24: "uint32_t", 32: "uint32_t"}
SHORT = (
    (re.compile(r"set_a8\(g, (.*)\);\n( *)set_anim\(g\);"), r"start_anim(g, \1);"),
    (re.compile(r"set_a8\(g, (.*)\);\n( *)sound_queue_at_object_long\(g\);"), r"play_sound_here(g, \1);"),
    (re.compile(r"set_a8\(g, (.*)\);\n( *)sound_queue_centred_long\(g\);"), r"play_sound_centred(g, \1);"),
)
LABEL_REACH = 0x100
HEADER = '#include "helpers.h"\n\n'
CHUNK = r"^ROUTINE(?:_RETURNS)?\({name}[,)].*?^}}\n"
JOBS = 7
DEEP = 5000


class Drafter:
    def __init__(self, cm, rom, starts, names, outputs=None, fields=None, leaks=(), fixed=None):
        self.cm, self.rom, self.starts = cm, rom, starts
        self._given, found, self._needs, self._keeps = live_registers(cm, starts, leaks, fixed, whole=True)
        for at, listed in (outputs or {}).items():
            found[at] = found.get(at, 0) | mask_of(listed)
        self._outs = found
        self._kills = written_registers(cm, starts, fixed)
        self.fields = fields or (lambda at, offset: None)
        self.ram, self.rom_labels = {}, {}
        for name, at in sorted(names.items()):
            if at >= 0x8000 and not 0x10000 <= at < 0x18000:
                self.rom_labels.setdefault(at, name)
            elif name.startswith("WRAM_"):
                self.ram.setdefault(at, name)
        self.ram_order, self.rom_order = sorted(self.ram), sorted(self.rom_labels)
        self.wide_code = {}

    def given(self, start, item):
        if item.site not in self._given:
            needs = 0
            for target in item.targets:
                needs |= self._needs.get(target, 0) | self.outs(start) & ~self._keeps.get(target, 0)
            return needs
        return self._given[item.site]

    def outs(self, at):
        return self._outs.get(at, 0)

    def kills(self, at):
        return self._kills.get(at, 0xFF)

    def body(self, start):
        seen, work = set(), [start]
        while work:
            at = work.pop()
            if at in seen or at not in self.cm.instrs or at != start and at in self.starts:
                continue
            seen.add(at)
            work.extend(d for d, is_call in successors(self.cm, self.cm.instrs[at]) if not is_call)
        return seen

    def pointer(self, at):
        target = self.cm.data_pointer_sites.get(at)
        return self.rom_name(target) if target is not None and target & 0x8000 else None

    def cases(self, instr, targets):
        table = instr.addr & 0xFF0000 | instr.operand
        found = {}
        for i in range(0, 0x200, 2):
            if table + i in self.cm.instrs:
                break
            spot = snes_to_pc(table + i)
            dest = instr.addr & 0xFF0000 | int.from_bytes(self.rom[spot : spot + 2], "little")
            if dest not in targets:
                if found:
                    break
                continue
            found[i] = dest
        if set(found.values()) != set(targets):
            raise CannotDraft("a jump table does not hold its targets")
        if any(d not in self.starts for d in targets):
            raise CannotDraft("a jump table leads into a routine")
        return found

    @staticmethod
    def _near(order, labels, at, reach):
        if at in labels:
            return labels[at]
        i = bisect_right(order, at) - 1
        if i >= 0 and at - order[i] < reach and at >> 16 == order[i] >> 16:
            return f"{labels[order[i]]} + {at - order[i]}u"
        return None

    def ram_name(self, at):
        if at < 0x20:
            return self.ram.get(at) or number_text(const(at, 8))
        return self._near(self.ram_order, self.ram, at, 0x10) or f"0x{at:04X}u"

    def rom_name(self, at):
        for ahead in range(1, 5):
            if at not in self.rom_labels and at + ahead in self.rom_labels:
                return f"{self.rom_labels[at + ahead]} - {ahead}u"
        return self._near(self.rom_order, self.rom_labels, at, LABEL_REACH) or f"0x{at:06X}u"

    def hardware_name(self, at):
        return HARDWARE.get(at) or f"0x{at:04X}u"

    def field(self, at, offset, indexed):
        at = at[0] if isinstance(at, tuple) else at
        return self.fields(at, offset) or number_text(const(offset, 8))

    def word_for(self, value):
        while value.op in ("low", "wide", "high") and value.args:
            value = value.args[0]
        if value.op == "load":
            place = value.data
            if place.space == "home":
                return {"a": "result", "x": "slot", "y": "second", "c": "carry", "z": "same", "n": "minus", "v": "overflow"}[place.name]
            if place.space in ("dp", "db"):
                return {"dp": "own_page", "db": "own_bank"}[place.space]
            text = self.field(place.site, place.offset, False) if place.space in ("obj", "near") else self.ram_name(place.offset) if place.space == "ram" else ""
            found = re.match(r"(?:[A-Z0-9]+_)([A-Z][A-Z0-9_]*)", text)
            if found:
                return found.group(1).lower()
        if value.width == 1:
            return "flag"
        if value.op == "phi" and value.data[1] in ("X", "Y"):
            return "index"
        return "value"

    def draft(self, start):
        reader = Reader(self, start)
        page = Page(reader, self)
        nodes = page.write()
        for node in nodes.values():
            if node.test:
                OPPOSITES[node.test.yes], OPPOSITES[node.test.no] = node.test.no, node.test.yes
        shaper = Shaper(nodes)
        lines, _ = shaper.shape()
        lines = drop_unread_lines(drop_last(lines, "return;"))
        kinds = {name: KINDS[value.width] for value, name in page.names.items()} | shaper.flags
        text = print_lines(declare(lines, kinds))
        for pattern, short in SHORT:
            text = pattern.sub(short, text)
        if not text:
            text = "    (void)g;\n"
        return f"ROUTINE({self.starts[start]}) {{\n{text}}}\n"


def place_drafts(text, order, drafts):
    text = (text or HEADER).replace('#include "game.h"\n', '#include "helpers.h"\n')
    for name in order:
        if name not in drafts:
            continue
        old = re.search(CHUNK.format(name=name), text, re.M | re.S)
        if old:
            text = text[: old.start()] + drafts[name] + text[old.end() :]
            continue
        earlier = [re.search(CHUNK.format(name=one), text, re.M | re.S) for one in order[: order.index(name)]]
        spot = max((found.end() for found in earlier if found), default=None)
        if spot is None:
            first = re.search(r"^ROUTINE", text, re.M)
            spot = first.start() if first else len(text)
            text = text[:spot] + drafts[name] + "\n" + text[spot:]
        else:
            text = text[:spot] + "\n" + drafts[name] + text[spot:]
    return text.rstrip("\n") + "\n"


def field_finder(cm, structs):
    base = structs.get("obj") or next(iter(structs.values()))

    def find(at, offset):
        instr = cm.instrs.get(at)
        if instr is None:
            return None
        found = None
        if instr.mode.startswith("absolute"):
            known = index_operand(structs, offset, cm.index_regs.get(at), instr.mode)
            found = known and known[1]
        elif cm.direct_page.get(at):
            known = direct_operand(None, structs, offset, cm.direct_page[at], "direct")
            found = known and known[2]
        if not found:
            field = base.field_at(offset)
            found = field and field[0] + (f"+{field[1]}" if field[1] else "")
        return found and re.sub(r"\+(\d+)", r" + \1u", found)

    return find


def project_drafter():
    rom, project = load_rom(rom_path()), load_project()
    cm = trace_project(rom, str(ROOT))
    names = {r.address: r.name for r in project.routines}
    fields = field_finder(cm, load_project_structs(str(ROOT)))
    return Drafter(cm, rom, names, project.names, {r.address: r.outputs for r in project.routines}, fields, load_leaks(LEAKS), swaps_stacks({name: at for at, name in names.items()}))


def _start():
    global drafter
    sys.setrecursionlimit(DEEP)
    drafter = project_drafter()


def _one(at):
    try:
        return at, drafter.draft(at), None
    except (CannotDraft, RecursionError, ValueError) as error:
        return at, None, str(error)


def draft_all(addresses):
    addresses = list(addresses)
    if len(addresses) < 40:
        _start()
        return [_one(at) for at in addresses]
    with Pool(JOBS, _start) as pool:
        return pool.map(_one, addresses, chunksize=20)


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("names", nargs="*")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args(argv)
    project = load_project()
    source = PORT / "src"
    ported = set(find_ported(source)) | set(find_ported(PORT / "play"))
    wanted = {r.address: r.name for r in project.routines if (r.name in args.names if args.names else r.name not in ported)}
    found = draft_all(wanted)
    drafts = {wanted[at]: text for at, text, _ in found if text}
    failed = {wanted[at]: error for at, _, error in found if error}
    if args.write:
        order = {}
        for one in project.routines:
            order.setdefault(project.files[one.name], []).append(one.name)
        for file, names in order.items():
            path = (source / file).with_suffix(".c")
            here = {name: drafts[name] for name in names if name in drafts}
            if here:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(place_drafts(path.read_text(encoding="utf-8") if path.is_file() else None, names, here), encoding="utf-8", newline="\n")
    elif args.names:
        print("\n".join(drafts.values()))
    for name, error in failed.items():
        print(f"{name}: {error}")
    print(f"{len(drafts)} drafted, {len(failed)} not")
    return 0


if __name__ == "__main__":
    sys.exit(main())
