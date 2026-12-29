import argparse
import struct
import sys
import zlib
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

from tools.console import Console
from tools.movie import Recorder, load_movie
from tools.picture import HEIGHT, WIDTH, screen, write_image
from tools.rom import ROOT, load_rom, rom_path, snes_to_pc
from tools.play_tas import STATES, saved_states
from tools.stages import STAGES, enter_stage

FOLDER = Path(ROOT) / "build" / "objects"
MOVIES = Path(ROOT) / "movies"
LISTS = {
    "special_objects": (0x0AE8, 0x20, 3),
    "shot_effects": (0x0B48, 0x20, 12),
    "vehicle": (0x0CC8, 0x40, 1),
    "enemies": (0x0D18, 0x40, 15),
    "shots": (0x10D8, 0x40, 9),
    "enemy_shots": (0x1318, 0x40, 8),
    "items": (0x1518, 0x30, 16),
    "effects": (0x1818, 0x20, 40),
}
CAMERA_X, CAMERA_Y = 0x1E5D, 0x1E60
PLAYER_X, PLAYER_Y = 0x09DD, 0x09E0
BOUNDS = ((0x1E66, 0), (0x1E68, 0x1F00), (0x1E6A, 0), (0x1E6C, 0x1F00), (0x1E6E, 0), (0x1E70, 0x1F00), (0x1E78, 0), (0x1E7E, 0x1F00))
SPAWN_LISTS = 0x3CCE4B
SPAWN_KINDS = ("items", "effects", "small_objects", "enemies")
RUN_UP, SPEED, STAY = 0x300, 4, 300
CELL = 96
EVERY = 4
TAS = "tas_1923m"
GLYPHS = "75557 26227 71747 71717 55711 74717 74757 71111 75757 75717 75755 65656 74447 65556 74747 74744".split()


def _word(ram, at):
    return ram[at] | ram[at + 1] << 8


def seen(ram):
    left, top = _word(ram, CAMERA_X), _word(ram, CAMERA_Y)
    for name, (base, stride, count) in LISTS.items():
        for slot in range(base, base + stride * count, stride):
            if not ram[slot] or not ram[slot + 0x0E] & 0x80:
                continue
            x, y = _word(ram, slot + 5) - left, _word(ram, slot + 8) - top
            if 0 <= x < WIDTH and 0 <= y < HEIGHT:
                yield name, ram[slot + 0x0A], ram[slot + 0x17] & 0x7F, x, y


def spawns(rom, stage):
    pointer = snes_to_pc(SPAWN_LISTS + 2 * stage)
    at = snes_to_pc(SPAWN_LISTS & 0xFF0000 | _word(rom, pointer))
    found, column = [], None
    while rom[at] != column:
        column = rom[at]
        at += 1
        while True:
            kind, y, number, param, x = struct.unpack_from("<BHBBH", rom, at)
            at += 7
            found.append((SPAWN_KINDS[kind & 3], number, param, x & 0x1FFF, y))
            if x & 0x8000:
                break
    return found


def crop(shot, x, y):
    out = bytearray(CELL * CELL * 3)
    for row in range(CELL):
        from_y = y - CELL // 2 + row
        if not 0 <= from_y < HEIGHT:
            continue
        first, last = max(0, x - CELL // 2), min(WIDTH, x + CELL // 2)
        line = shot[(from_y * WIDTH + first) * 3 : (from_y * WIDTH + last) * 3]
        at = (row * CELL + first - (x - CELL // 2)) * 3
        out[at : at + len(line)] = line
    return bytes(out)


def digits(cell, number):
    out = bytearray(cell)
    for place, digit in enumerate(f"{number:02X}"):
        for row, bits in enumerate(GLYPHS[int(digit, 16)]):
            for column in range(3):
                colour = b"\xff\xff\0" if int(bits) >> (2 - column) & 1 else b"\0\0\0"
                for dy in range(2):
                    at = ((2 * row + dy) * CELL + 2 * (4 * place + column)) * 3
                    out[at : at + 6] = colour * 2
    return bytes(out)


class Sheet:
    def __init__(self, keep=6):
        self.keep = keep
        self.cells = {}

    def wants(self, name, kind, look, frame):
        have = self.cells.get((name, kind), {})
        return look not in have and len(have) < self.keep

    def add(self, name, kind, look, frame, cell):
        self.cells.setdefault((name, kind), {})[look] = cell

    def join(self, other):
        for (name, kind), cells in other.cells.items():
            for look, cell in cells.items():
                if self.wants(name, kind, look, 0):
                    self.add(name, kind, look, 0, cell)


def look(console, sheet, frame, buttons=0):
    wanted = [one for one in seen(console.ram) if sheet.wants(one[0], one[1], one[2], frame)] if frame % EVERY == 0 else []
    console.frame(buttons, bool(wanted))
    if wanted:
        keep(console, sheet, frame, wanted)


def keep(console, sheet, frame, wanted):
    shot = screen(console.picture())
    if max(shot) > 0x40:
        for name, kind, number, x, y in wanted:
            sheet.add(name, kind, number, frame, digits(crop(shot, x, y), kind))


def look_ahead(console, sheet, frame, buttons):
    if frame % EVERY or not any(sheet.wants(one[0], one[1], one[2], frame) for one in seen(console.ram)):
        return
    state = console.save()
    console.frame(buttons, True)
    keep(console, sheet, frame, [one for one in seen(console.ram) if sheet.wants(one[0], one[1], one[2], frame)])
    console.load(state)


def watch_part(name, first, state, last, count):
    console = Console(load_rom(rom_path()))
    sheet = Sheet(count)
    movie = load_movie(MOVIES / f"{name}.txt")
    try:
        console.start_steps()
        console.load(zlib.decompress(state.read_bytes()))
        for step in range(first, last):
            movie.play_part(console, step, step + 1)
            look_ahead(console, sheet, step, movie.steps[step].buttons)
    finally:
        console.close()
    return sheet


def watch(path, keep):
    console = Console(load_rom(rom_path()))
    sheet = Sheet(keep)
    try:
        for frame, step in enumerate(load_movie(path).steps):
            for address, value in step.pokes:
                console.ram[address] = value
            look(console, sheet, frame, step.buttons)
    finally:
        console.close()
    return sheet


def fly(console, sheet, held, x, y):
    ram = console.ram
    start = max(0, x - RUN_UP)
    for frame in range((x - start) // SPEED + STAY):
        for address, value in held:
            ram[address] = value
        left = min(start + frame * SPEED, max(0, x - 0xA0))
        for address, value in BOUNDS + ((PLAYER_X, left + 0x80), (PLAYER_Y, y)):
            struct.pack_into("<H", ram, address, value)
        if frame == 0:
            struct.pack_into("<H", ram, CAMERA_X, left)
            struct.pack_into("<H", ram, CAMERA_Y, max(0, y - 0x80))
        look(console, sheet, frame)


def visit(stage, known, keep):
    rom = load_rom(rom_path())
    console = Console(rom)
    sheet = Sheet(keep)
    try:
        recorder = Recorder(console)
        enter_stage(recorder, stage, False)
        held, state = tuple(recorder.held.items()), console.save()
        for name, kind, _, x, y in spawns(rom, stage):
            if name in LISTS and (name, kind) not in known and (name, kind) not in sheet.cells:
                console.load(state)
                fly(console, sheet, held, x, y)
    finally:
        console.close()
    return sheet


def _watch(work):
    return watch(*work)


def _watch_part(work):
    return watch_part(*work)


def _visit(work):
    return visit(*work)


def write_sheets(sheet, folder, rows):
    folder.mkdir(parents=True, exist_ok=True)
    blank = bytes(CELL * CELL * 3)
    for name in LISTS:
        kinds = sorted(kind for one, kind in sheet.cells if one == name)
        for part in range(0, len(kinds), rows):
            lines = [list(sheet.cells[name, kind].values()) for kind in kinds[part : part + rows]]
            cells = [cell for line in lines for cell in line + [blank] * (sheet.keep - len(line))]
            write_image(folder / f"{name}_{part // rows}.png", cells, CELL, CELL, sheet.keep)
        print(f"{name}: {' '.join(f'{kind:02X}' for kind in kinds)}")


def main(argv=None):
    parser = argparse.ArgumentParser(prog="object_sheet")
    parser.add_argument("movies", nargs="*")
    parser.add_argument("--keep", type=int, default=6)
    parser.add_argument("--rows", type=int, default=8)
    parser.add_argument("--spawns", action="store_true")
    parser.add_argument("--tas", action="store_true")
    options = parser.parse_args(argv)
    movies = options.movies or sorted(p for p in MOVIES.glob("*.txt") if p.stem != TAS)
    whole = Sheet(options.keep)
    with ProcessPoolExecutor(7) as pool:
        for sheet in pool.map(_watch, [(movie, options.keep) for movie in movies]):
            whole.join(sheet)
        if options.tas:
            saved = saved_states(STATES / TAS)
            parts = [(TAS, first, state, last, options.keep) for (first, state), (last, _) in zip(saved, saved[1:])]
            for sheet in pool.map(_watch_part, parts):
                whole.join(sheet)
        if options.spawns:
            known = frozenset(whole.cells)
            for sheet in pool.map(_visit, [(stage, known, options.keep) for stage in STAGES]):
                whole.join(sheet)
    write_sheets(whole, FOLDER, options.rows)
    return 0


if __name__ == "__main__":
    sys.exit(main())
