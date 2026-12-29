from tools.rom import canonical, fmt_addr, is_rom_address, snes_to_pc

PALETTE_BANK = 0x0C
END_WORD = 0xFFFF
WIREFRAME_ENTRY = 4
LINE_BYTES = 5
LEVEL_TILES_ENTRY = 9


class Walker:
    def __init__(self, rom):
        self.rom = rom
        self.sites = {}
        self.split = {}
        self.distances = {}

    def number(self, at, size):
        pc = snes_to_pc(at)
        return int.from_bytes(self.rom[pc:pc + size], "little")

    def add(self, at, bank=None):
        value = self.number(at, 3) if bank is None else bank << 16 | self.number(at, 2)
        self.sites[at] = bank
        return canonical(value)

    def add_high_first(self, at):
        target = at & 0xFF0000 | self.number(at, 1) << 8 | self.number(at + 1, 1)
        self.split.update({at: (target, 8), at + 1: (target, 0)})


def _pointers(walker, start, stop, size, bank, count):
    targets = []
    end = start + size * count if count else stop or start | 0xFFFF
    at = start
    while at + size <= end:
        target = walker.add(at, bank)
        targets.append(target)
        if not count and target > start:
            end = min(end, target)
        at += size
    if not count and not stop and end == start | 0xFFFF:
        raise ValueError(f"pointer table {fmt_addr(start)} needs a count")
    return targets


def words(walker, start, stop=None, bank=None, count=None):
    return _pointers(walker, start, stop, 2, start >> 16 if bank is None else bank, count)


def longs(walker, start, stop=None, bank=None, count=None):
    return _pointers(walker, start, stop, 3, None, count)


def tile_sets(walker, start, stop=None, bank=None, count=None):
    offsets = set()
    at = start
    while not offsets or at < start + min(offsets):
        offsets |= {walker.number(at, 2)} - {0}
        at += 2
    for offset in offsets:
        at = start & 0xFF0000 | start + offset & 0xFFFF
        while walker.number(at, 1):
            if is_rom_address(walker.number(at + 1, 3)):
                walker.add(at + 1)
            if walker.number(at + 4, 2) & 0x8000:
                break
            at += 6


def tile_loads(walker, start, stop=None, bank=None, count=None):
    at = start
    while not walker.number(at, 2) & 1:
        if is_rom_address(walker.number(at + 4, 3)):
            walker.add(at + 4)
        at += 7


def palette_script(walker, start, stop=None, bank=None, count=None):
    at = start + 2
    seen = set()
    while at not in seen:
        seen.add(at)
        if walker.number(at, 1):
            walker.add(at + 1, PALETTE_BANK)
            at += 3
        else:
            at = (at & 0xFF0000) | (at + 1 + walker.number(at + 1, 2) & 0xFFFF)


def palette_list(walker, start, stop=None, bank=None, count=None):
    at = start
    while walker.number(at, 1):
        walker.add(at + 1, PALETTE_BANK)
        at += 4


def _level_lists(walker, start):
    levels = _offsets(walker, start, start, None)
    return set(_offsets(walker, start, min(levels), None)) - {start + END_WORD}


def level_palettes(walker, start, stop=None, bank=None, count=None):
    for at in _level_lists(walker, start):
        while walker.number(at, 2) != END_WORD:
            walker.add(at, PALETTE_BANK)
            at += 3


def level_tiles(walker, start, stop=None, bank=None, count=None):
    for at in _level_lists(walker, start):
        while walker.number(at, 2):
            if is_rom_address(walker.number(at + 4, 3)):
                walker.add(at + 4)
            at += LEVEL_TILES_ENTRY


def wireframes(walker, start, stop=None, bank=None, count=None):
    for at in range(start, start + WIREFRAME_ENTRY * count, WIREFRAME_ENTRY):
        first = walker.add(at, start >> 16)
        for line in range(walker.number(at + 2, 2)):
            for point in (first + LINE_BYTES * line, first + LINE_BYTES * line + 2):
                if walker.number(point, 2) != END_WORD:
                    walker.add_high_first(point)


def sound_streams(walker, start, stop=None, bank=None, count=None):
    end = None
    at = start
    while end is None or at < end:
        distance = walker.number(at, 3)
        if distance:
            target = start + (distance & 0xFF0000) + (distance & 0x7FFF)
            walker.distances[at] = target
            end = min(end or target, target)
        at += 3


def _offsets(walker, base, at, end):
    found = []
    while end is None or at < end:
        found.append(base + walker.number(at, 2))
        end = min(found)
        at += 2
    return found


TABLES = {"words": words, "longs": longs}
RECORDS = {
    "tile_sets": tile_sets,
    "tile_loads": tile_loads,
    "palette_script": palette_script,
    "palette_list": palette_list,
    "level_palettes": level_palettes,
    "level_tiles": level_tiles,
    "wireframes": wireframes,
    "sound_streams": sound_streams,
}
FORMS = {**TABLES, **RECORDS}


def walk_table(walker, table):
    targets = []
    for start in table.at:
        found = FORMS[table.form](walker, canonical(start), bank=table.bank, count=table.count)
        targets += found or []
    if table.to is None:
        return
    starts = sorted(set(targets))
    leaves = []
    for start, stop in zip(starts, starts[1:] + [None]):
        stop = min((leaf for leaf in leaves if start < leaf <= (stop or start | 0xFFFF)), default=stop)
        leaves += FORMS[table.to](walker, start, stop=stop) or []


def walk_tables(rom, tables):
    walker = Walker(rom)
    for table in tables:
        walk_table(walker, table)
    return walker
