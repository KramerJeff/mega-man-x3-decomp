from dataclasses import dataclass, field

from tools.rom import pc_to_snes, snes_to_pc
from tools.spc_decode import format_spc
from tools.spc_trace import spc_trace
from tools.spc_track import SEQUENCE_BYTES, walk_tracks

SWAP = "function spc_be(value) = ((value&$FF)<<8)|((value>>8)&$FF)"
KINDS = ("music", "effects", "effect_pointers", "directories", "instruments", "samples", "plain")
MUSIC_POINTERS = 8
INSTRUMENT_BYTES = 6
BRR_BYTES = 9
ROW = 16


@dataclass(frozen=True)
class Driver:
    at: int
    entries: tuple
    code_tables: tuple = ()
    data: tuple = ()


@dataclass(frozen=True)
class SoundMap:
    table: int
    driver: Driver = None
    music: tuple = ()
    effects: tuple = ()
    effect_pointers: tuple = ()
    directories: tuple = ()
    instruments: tuple = ()
    samples: tuple = ()
    plain: tuple = ()
    strays: tuple = ()

    def kind_of(self, aram):
        if self.driver and aram == self.driver.at:
            return "driver"
        for kind in KINDS:
            if aram in getattr(self, kind):
                return kind
        raise ValueError(f"sound: no rule covers the block at sound RAM ${aram:04X}")


@dataclass(frozen=True)
class SoundBlock:
    aram: int
    at: int
    data: bytes


@dataclass(frozen=True)
class Upload:
    number: int
    at: int
    size: int
    entry: int
    blocks: tuple


@dataclass
class Sound:
    layout: SoundMap
    uploads: list
    driver: object = None


@dataclass
class _Plan:
    prefix: str
    names: dict = field(default_factory=dict)
    rows: list = field(default_factory=list)
    raw: int = 0
    inner: dict = field(default_factory=dict)
    strays: set = field(default_factory=set)

    def name(self, what, at):
        return self.names.setdefault(at, f"{self.prefix}_{what}_{at:04X}")


def read_uploads(rom, table, distances):
    uploads = []
    for site, start in sorted(distances.items()):
        at = pc = snes_to_pc(start)
        blocks = []
        while True:
            size = int.from_bytes(rom[pc:pc + 2], "little")
            aram = int.from_bytes(rom[pc + 2:pc + 4], "little")
            pc += 4
            if not size:
                break
            if pc + size > len(rom) or aram + size > 0x10000:
                raise ValueError(f"sound upload at ${start:06X} does not end")
            blocks.append(SoundBlock(aram, pc_to_snes(pc), rom[pc:pc + size]))
            pc += size
        uploads.append(Upload((site - table) // 3, start, pc - at, aram, tuple(blocks)))
    return uploads


def trace_sound(rom, layout, distances):
    sound = Sound(layout, read_uploads(rom, layout.table, distances))
    for upload in sound.uploads:
        for block in upload.blocks:
            if layout.kind_of(block.aram) == "driver":
                sound.driver = spc_trace(block.data, block.aram, layout.driver.entries, layout.driver.code_tables)
    return sound


def _word(data, at, order):
    return int.from_bytes(data[at:at + 2], order)


def _bytes(data):
    return [(1, f"${b:02X}") for b in data]


def _inside(block, at):
    return block.aram <= at < block.aram + len(block.data)


def _pointer_run(block, at, count=None, known=()):
    end = block.aram + len(block.data) if count is None else at + 2 * count
    end = min([end] + [t for t in known if _inside(block, t)])
    found = {}
    while at < end:
        target = _word(block.data, at - block.aram, "big")
        found[at] = target
        if count is None and at < target < end and _inside(block, target):
            end = target
        at += 2
    return found


def _pointers(kind, block, known):
    if kind == "music":
        return block.aram, _pointer_run(block, block.aram, MUSIC_POINTERS)
    if kind == "effects":
        return block.aram + 2, _pointer_run(block, block.aram + 2, known=known)
    return block.aram, _pointer_run(block, block.aram)


def _swapped(plan, target):
    if not target:
        return (2, "$0000")
    if target in plan.inner:
        return (2, f"spc_be({plan.inner[target]})")
    if target not in plan.names:
        plan.raw += 1
        return (2, f"spc_be(${target:04X})")
    return (2, f"spc_be({plan.names[target]})")


def _name_tracks(plan, block, starts, sequences, strays):
    refs = {}
    for head in sequences:
        plan.name("sequence", head)
        for at, target in _pointer_run(block, head + 1, 8).items():
            refs[at] = target
            starts.add(target)
    for at in sorted(starts):
        plan.name("track", at)
    lists = {at for head in sequences for at in range(head, head + SEQUENCE_BYTES)}
    sizes, jumps = walk_tracks(block.data, block.aram, sorted(starts), lists, strays)
    for target in sorted(jumps.values()):
        if target in sizes:
            plan.name("loop", target)
    plan.strays |= set(jumps.values()) & set(strays)
    plan.inner.update({at: f"${at:04X}" for at in plan.strays})
    for target in sorted(set(jumps.values()) - set(sizes) - set(strays)):
        before = max(at for at in plan.names if block.aram <= at < target)
        plan.inner[target] = f"{plan.names[before]}+{target - before}"
    return {**refs, **jumps}, sizes


def _sequence_rows(plan, block, at, end, refs, sizes, sequences):
    def cell(byte_at):
        return (1, f"${block.data[byte_at - block.aram]:02X}")

    def op(byte_at):
        return block.data[byte_at - block.aram]

    while at < end:
        row = [at]
        if at in sequences:
            row += [cell(at)] + [_swapped(plan, refs[w]) for w in range(at + 1, at + SEQUENCE_BYTES, 2)]
            size = SEQUENCE_BYTES
        elif at in sizes and op(at) < 0x20:
            size = sizes[at]
            byte_at = at
            while byte_at < at + size:
                wide = byte_at in refs
                row.append(_swapped(plan, refs[byte_at]) if wide else cell(byte_at))
                byte_at += 2 if wide else 1
        else:
            note = at in sizes
            size = 0
            while size < ROW and at + size < end:
                here = at + size
                if size and here in plan.names or here in sequences:
                    break
                if (here in sizes) != note or note and op(here) < 0x20:
                    break
                row.append(cell(here))
                size += 1
        plan.rows.append(row)
        at += size


def _sample_ends(block, starts):
    ends = {}
    for start in starts:
        at = start - block.aram
        while at + BRR_BYTES <= len(block.data) and not block.data[at] & 1:
            at += BRR_BYTES
        ends[start] = block.aram + at + BRR_BYTES
    return ends


def _plain_rows(plan, block, width):
    points = sorted({at for at in plan.names if _inside(block, at)} | {block.aram})
    for lo, hi in zip(points, points[1:] + [block.aram + len(block.data)]):
        for at in range(lo, hi, width):
            plan.rows.append([at] + _bytes(block.data[at - block.aram:min(at + width, hi) - block.aram]))


def _directory_rows(plan, block, ends):
    for at in range(0, len(block.data), 4):
        start, loop = _word(block.data, at, "little"), _word(block.data, at + 2, "little")
        row = [block.aram + at]
        if start in ends and start <= loop < ends[start]:
            name = plan.names[start]
            row += [(2, name), (2, name if loop == start else f"{name}+{loop - start}")]
        else:
            plan.raw += 1
            row += [(2, f"${start:04X}"), (2, f"${loop:04X}")]
        plan.rows.append(row)


def _driver_rows(plan, block, spc):
    end = block.aram + len(block.data)
    at = block.aram
    while at < end:
        if at in spc.instrs:
            instr = spc.instrs[at]
            plan.rows.append([at, (instr.size, format_spc(instr, plan.names), "code")])
            at += instr.size
        elif at in spc.tables:
            words = spc.tables[at]
            plan.rows += [[at + 2 * i, (2, plan.names[w])] for i, w in enumerate(words)]
            at += 2 * len(words)
        else:
            stop = at + 1
            while stop < end and stop - at < ROW and stop not in spc.instrs and stop not in spc.tables and stop not in plan.names:
                stop += 1
            plan.rows.append([at] + _bytes(block.data[at - block.aram:stop - block.aram]))
            at = stop


def _plan_upload(sound, upload):
    layout = sound.layout
    plan = _Plan(f"spc_{upload.number:02X}")
    kinds = [(layout.kind_of(b.aram), b) for b in upload.blocks]
    runs = {}
    tracks = {}
    ends = {}
    for kind, block in kinds:
        if kind == "driver":
            driver = sound.driver
            for at in driver.labels | set(driver.tables) | set(layout.driver.data):
                plan.names[at] = f"spc_{at:04X}"
            if block.aram not in plan.names:
                plan.name("driver", block.aram)
        elif kind in ("music", "effects", "effect_pointers"):
            if kind == "effects":
                plan.name("header", block.aram)
            known = {t for found in runs.values() for t in found.values() if t}
            at, runs[block.aram] = _pointers(kind, block, known)
            plan.name("pointers", at)
    targets = {t for found in runs.values() for t in found.values() if t}
    starts = {int.from_bytes(b.data[i:i + 2], "little") for k, b in kinds if k == "directories" for i in range(0, len(b.data), 4)}
    for kind, block in kinds:
        here = {t for t in targets if _inside(block, t)}
        if kind == "music":
            tracks[block.aram] = (*_name_tracks(plan, block, here, (), layout.strays), ())
        elif kind == "effects":
            tracks[block.aram] = (*_name_tracks(plan, block, set(), sorted(here), layout.strays), here)
        elif kind == "samples":
            found = sorted(s for s in starts if _inside(block, s))
            ends.update(_sample_ends(block, found))
            for start in found:
                plan.name("sample", start)
            plan.name("sample", block.aram)
        elif kind != "driver":
            plan.name({"directories": "directory"}.get(kind, kind), block.aram)
    parts = []
    for kind, block in kinds:
        plan.rows = []
        if kind == "driver":
            _driver_rows(plan, block, sound.driver)
        elif kind == "directories":
            _directory_rows(plan, block, ends)
        elif kind in ("instruments", "samples", "plain"):
            _plain_rows(plan, block, {"instruments": INSTRUMENT_BYTES, "samples": BRR_BYTES}.get(kind, ROW))
        else:
            run = runs[block.aram]
            first = min(run)
            if first > block.aram:
                plan.rows.append([block.aram] + _bytes(block.data[:first - block.aram]))
            cells = [_swapped(plan, t) for t in run.values()]
            for i in range(0, len(cells), 8):
                plan.rows.append([first + 2 * i] + cells[i:i + 8])
            if kind != "effect_pointers":
                refs, sizes, sequences = tracks[block.aram]
                _sequence_rows(plan, block, max(run) + 2, block.aram + len(block.data), refs, sizes, sequences)
        parts.append((kind, block, plan.rows))
    return plan, parts


class _Writer:
    def __init__(self, at):
        self.pc = snes_to_pc(at)
        self.start = at
        self.begun = self.pc
        self.lines = []
        self.done = {}
        self.aram = None

    def text(self, line):
        self.lines.append(line)

    def base(self, aram):
        self.aram = aram
        self.text("base off" if aram is None else f"base ${aram:04X}")

    def _cut(self):
        if self.aram is not None:
            self.text("base off")
        self.finish()
        if self.aram is not None:
            self.text(f"base ${self.aram:04X}")

    def finish(self):
        if self.pc > self.begun:
            self.done[self.start] = (self.pc - self.begun, "\n".join(self.lines))
        self.start, self.begun, self.lines = pc_to_snes(self.pc), self.pc, []

    def _advance(self, size):
        self.pc += size
        if self.aram is not None:
            self.aram += size

    def _flush(self, pending):
        if pending:
            word = {1: "db", 2: "dw"}[pending[0][0]]
            self.text(f"{word} " + ",".join(text for _, text in pending))
            pending.clear()

    def row(self, cells):
        pending = []
        for cell in cells:
            size, text = cell[:2]
            if self.pc > self.begun and self.pc % 0x8000 == 0:
                self._flush(pending)
                self._cut()
            if len(cell) == 3:
                if self.pc % 0x8000 + size > 0x8000:
                    raise ValueError(f"sound driver code crosses a bank at ${pc_to_snes(self.pc):06X}")
                self.text(text)
                self._advance(size)
                continue
            if size == 2 and self.pc % 0x8000 == 0x7FFF:
                inner = f"({text})" if set("+-") & set(text) else text
                self._flush(pending)
                self.text(f"db {inner}&$FF")
                self._advance(1)
                self._cut()
                self.text(f"db {inner}>>8")
                self._advance(1)
                continue
            if pending and pending[0][0] != size:
                self._flush(pending)
            pending.append((size, text))
            self._advance(size)
        self._flush(pending)


def _write_upload(sound, upload):
    plan, parts = _plan_upload(sound, upload)
    out = _Writer(upload.at)
    for kind, block, rows in parts:
        end = block.aram + len(block.data)
        last = f"{plan.prefix}_end_{end:04X}"
        out.row([(2, f"{last}-{plan.names[block.aram]}"), (2, f"${block.aram:04X}")])
        out.base(block.aram)
        if kind == "driver":
            out.text("arch spc700")
        for at, *cells in rows:
            if at in plan.names:
                out.text(f"{plan.names[at]}:")
            out.row(cells)
        if kind == "driver":
            out.text("arch 65816")
        out.text(f"{last}:")
        out.base(None)
    entry = plan.names.get(upload.entry, f"${upload.entry:04X}")
    out.row([(2, "$0000"), (2, entry)])
    out.finish()
    return out.done, plan


def sound_lines(rom, sound):
    lines = {}
    raw = 0
    unused = set(sound.layout.strays)
    for upload in sound.uploads:
        found, plan = _write_upload(sound, upload)
        lines.update(found)
        raw += plan.raw
        unused -= plan.strays
    if unused:
        raise ValueError(f"sound: no track uses the stray address ${min(unused):04X}")
    return lines, raw
