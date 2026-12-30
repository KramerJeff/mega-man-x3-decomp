import os
import random
import tempfile
import zlib
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path

from tools.console import Console, button_mask
from tools.rom import load_rom, rom_path

LEVEL = 0x1FAE
MODE = 0x00D0
PLAYER_X = 0x09DD
PLAYER_Y = 0x09E0
HEALTH = 0x09FF
LIVES = 0x1FB4
MAX_HEALTH = 0x1FD2
CAMERA_X, CAMERA_Y = 0x1E5D, 0x1E60
CAMERA_BOUNDS = ((0x1E66, 0), (0x1E68, 0x1F00), (0x1E6A, 0), (0x1E6C, 0x1F00), (0x1E6E, 0), (0x1E70, 0x1F00), (0x1E78, 0), (0x1E7E, 0x1F00))
ENEMIES = range(0x0D18, 0x10D8, 0x40)
ENEMY_HEALTH = 0x27
TOUGH = 8
CELL_SHIFT = 6
IN_PLAY = "0204"
DYING = ("020406", "020A")

B, Y, A, X = (button_mask(name) for name in "byax")
UP, DOWN, LEFT, RIGHT = (button_mask(name) for name in ("up", "down", "left", "right"))
SHOULDERS = (button_mask("l"), button_mask("r"))
WAYS = (RIGHT, RIGHT, RIGHT, RIGHT, LEFT, LEFT, UP, DOWN, 0, RIGHT | UP, LEFT | UP)
CLIMB_PERIOD = 14
CLIMB_HOLD = 9


@dataclass
class Cell:
    key: tuple
    state: bytes
    parent: "Cell | None"
    inputs: list
    tries: int = 0


@dataclass
class Archive:
    cells: dict = field(default_factory=dict)

    def add(self, key, state, parent, inputs):
        if key in self.cells:
            return None
        cell = self.cells[key] = Cell(key, state, parent, inputs)
        return cell

    def path(self, cell):
        parts = []
        while cell is not None:
            parts.append(cell.inputs)
            cell = cell.parent
        return [mask for part in reversed(parts) for mask in part]

    def pick(self, dice):
        cells = list(self.cells.values())
        weights = [rank**2 / (1 + cell.tries) for rank, cell in enumerate(cells, 1)]
        return dice.choices(cells, weights)[0]


def _tap(mask, count):
    return [mask if i % 4 < 2 else 0 for i in range(count)]


def macro(dice):
    kind = dice.randrange(12)
    way = dice.choice(WAYS)
    count = dice.randint(4, 40)
    if kind < 3:
        fire = _tap(Y, count)
        return [way | fire[i] for i in range(count)]
    if kind < 6:
        hold = dice.randint(4, 28)
        fire = _tap(Y, count + hold)
        return [way | fire[i] | (B if i < hold else 0) for i in range(hold + count)]
    if kind < 8:
        return [way | A | (B if i >= 4 else 0) for i in range(count + 4)]
    if kind == 8:
        side = dice.choice((LEFT, RIGHT))
        return [side | (B if i % CLIMB_PERIOD < CLIMB_HOLD else 0) for i in range(CLIMB_PERIOD * dice.randint(2, 8))]
    if kind == 9:
        return [way | Y] * dice.randint(30, 110) + [way]
    if kind == 10:
        return [dice.choice(SHOULDERS)] * 3 + [0] * 3 + [way | mask for mask in _tap(Y, count)]
    return [dice.choice((0, X, DOWN, UP | Y))] * count


def spread(items, parts):
    items = list(items)
    return [items[i::parts] for i in range(parts)]


def word(ram, address):
    return ram[address] | ram[address + 1] << 8


def toughest(ram):
    health = max((ram[at + ENEMY_HEALTH] & 0x7F for at in ENEMIES if ram[at]), default=0)
    return health >> 2 if health >= TOUGH else 0


def place(ram):
    mode = bytes(ram[MODE : MODE + 4]).hex().upper()
    if mode.startswith(DYING):
        return None
    if not mode.startswith(IN_PLAY):
        return (mode, ram[LEVEL])
    return (mode, ram[LEVEL], word(ram, PLAYER_X) >> CELL_SHIFT, word(ram, PLAYER_Y) >> CELL_SHIFT, toughest(ram))


CLEARED = "02040A"


def best_cell(archive, stage):
    cells = [cell for cell in archive.cells.values() if len(cell.key) > 1]
    done = [cell for cell in cells if cell.key[1] != stage or cell.key[0].startswith(CLEARED)]
    return done[0] if done else cells[-1]


def wander(console, held, state, seed, macros):
    dice = random.Random(seed)
    console.load(zlib.decompress(state))
    ram = console.ram
    lives = ram[LIVES]
    seen = {place(ram)}
    inputs, found = [], []
    for _ in range(macros):
        for mask in macro(dice):
            for address, value in held:
                ram[address] = value
            console.frame(mask, False)
            inputs.append(mask)
        key = place(ram)
        if key is None or ram[LIVES] < lives:
            break
        if key not in seen:
            seen.add(key)
            found.append((key, zlib.compress(console.save(), 1), list(inputs)))
    return found


_console = None
_held = ()


def _start_worker(held):
    global _console, _held
    _console = Console(load_rom(rom_path()), facts=True)
    _held = held


def _work(jobs):
    return [wander(_console, _held, *job) for job in jobs]


def _save_worker_facts(folder):
    path = os.path.join(folder, f"{os.getpid()}.log")
    if not os.path.exists(path):
        _console.write_facts(path)
    return path


class Explorer:
    def __init__(self, state, held=(), seed=0, workers=None, macros=12, jobs=6):
        self.workers = workers or max(1, (os.cpu_count() or 2) - 3)
        self.pool = ProcessPoolExecutor(self.workers, initializer=_start_worker, initargs=(held,))
        self.dice = random.Random(seed)
        self.archive = Archive()
        self.archive.add(("start",), zlib.compress(state, 1), None, [])
        self.macros = macros
        self.jobs = jobs

    def round(self):
        cells = [self.archive.pick(self.dice) for _ in range(self.workers * self.jobs)]
        work = [(cell.state, self.dice.getrandbits(32), self.macros) for cell in cells]
        added = []
        for chosen, results in zip(spread(cells, self.workers), self.pool.map(_work, spread(work, self.workers))):
            for cell, found in zip(chosen, results):
                cell.tries += 1
                for key, state, inputs in found:
                    new = self.archive.add(key, state, cell, inputs)
                    if new:
                        added.append(new)
        return added

    def write_facts(self, path):
        with tempfile.TemporaryDirectory() as folder:
            logs = set(self.pool.map(_save_worker_facts, [folder] * self.workers * 8))
            with open(path, "w", encoding="ascii", newline="\n") as out:
                for log in sorted(logs):
                    out.write(Path(log).read_text(encoding="ascii"))

    def close(self):
        self.pool.shutdown()
