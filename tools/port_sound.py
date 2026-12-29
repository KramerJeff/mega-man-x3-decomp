import argparse
import ctypes
import random
import sys
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass
from functools import lru_cache
from pathlib import Path

from tools.host import HOST_DIR, LAKESNES, LAKESNES_FILES, find_clang
from tools.hints import load_project_hints
from tools.movie import load_movie
from tools.port import PORT, compile_all, link, source_files
from tools.rom import ROOT, load_rom, rom_path, snes_to_pc
from tools.sound import read_uploads
from tools.spc_trace import spc_trace

KINDS = ("start", "tick", "command", "upload")
MESSAGE_BYTES = 1024
SOURCES = PORT / "sound"
MOVIES = Path(ROOT) / "movies"
SONG_UPLOADS = range(0x11, 0x4D)
EFFECT_UPLOADS = range(0x57, 0x62)
PLAY_AGAIN = 0xFB
TABLE = 0x098000
COUNT = 100
UPLOAD_COMMANDS = (0xF9, 0xFA)
VOICE_STATE = (*range(0x00, 0xA0), *range(0xB0, 0xB3), 0xB4, *range(0xC0, 0xC4), *range(0xC5, 0xE0), *range(0x100, 0x158), *range(0x200, 0x2C0))


@dataclass
class SoundResult:
    same: int
    different: int
    outside: int
    message: str


def build_sound(folder, sources):
    folder = Path(folder)
    objects = folder / "obj"
    objects.mkdir(parents=True, exist_ok=True)
    clang = find_clang()
    flags = ["-std=c11", "-O1", "-D_CRT_SECURE_NO_WARNINGS", f"-I{PORT / 'include'}", f"-I{HOST_DIR}", "-isystem", str(LAKESNES)]
    strict = ["-Wall", "-Wextra", "-Werror"]
    headers = [PORT / "include" / "sound.h", *HOST_DIR.glob("*.h"), *(PORT / "sound").rglob("*.h")]
    work = [(path, objects / f"port_{path.stem}.o", strict, headers) for path in source_files(sources)]
    work += [(path, objects / f"check_{path.stem}.o", strict, headers) for path in (PORT / "sound_check").glob("*.c")]
    work += [(path, objects / f"core_{path.stem}.o", ["-w"], []) for path in HOST_DIR.glob("*.c") if path.stem != "api"]
    work += [(LAKESNES / f"{name}.c", objects / f"snes_{name}.o", ["-w"], []) for name in LAKESNES_FILES]
    compile_all(clang, flags, work)
    library = folder / "sound.dll"
    link(clang, library, [job[1] for job in work], PORT / "sound_check" / "check.def")
    return library


class SoundCheck:
    def __init__(self, path):
        lib = ctypes.CDLL(str(path))
        number, pointer = ctypes.c_uint32, ctypes.c_void_p
        lib.sc_new.restype = pointer
        lib.sc_work_ram.restype = pointer
        lib.sc_covered.restype = pointer
        lib.sc_tick.restype = lib.sc_command.restype = ctypes.c_bool
        lib.sc_peek.restype = number
        for name, kinds in {
            "free": [], "start": [], "tick": [], "work_ram": [], "covered": [], "watch": [ctypes.c_char_p, number], "frame": [number],
            "load": [ctypes.c_char_p], "poke": [number, number], "peek": [number], "command": [number] * 4,
            "tally": [number, ctypes.POINTER(number), ctypes.c_char_p],
        }.items():
            getattr(lib, f"sc_{name}").argtypes = [pointer, *kinds]
        self.lib = lib
        self.checker = lib.sc_new()

    def load(self, ram):
        self.lib.sc_load(self.checker, bytes(ram))

    def start(self):
        self.lib.sc_start(self.checker)

    def tick(self):
        return self.lib.sc_tick(self.checker)

    def command(self, command, first=0, second=0, third=0):
        return self.lib.sc_command(self.checker, command, first, second, third)

    def poke(self, at, value):
        self.lib.sc_poke(self.checker, at, value)

    def play(self, rom, steps):
        self.lib.sc_watch(self.checker, rom, len(rom))
        ram = (ctypes.c_uint8 * 0x20000).from_address(self.lib.sc_work_ram(self.checker))
        for buttons, pokes in steps:
            for address, value in pokes:
                ram[address] = value
            self.lib.sc_frame(self.checker, buttons)

    def results(self):
        counts = (ctypes.c_uint32 * 3)()
        message = ctypes.create_string_buffer(MESSAGE_BYTES)
        found = {}
        for number, kind in enumerate(KINDS):
            self.lib.sc_tally(self.checker, number, counts, message)
            found[kind] = SoundResult(*counts, message.value.decode())
        return found

    def reached(self):
        covered = ctypes.string_at(self.lib.sc_covered(self.checker), 0x10000)
        return {at for at, hit in enumerate(covered) if hit}


@lru_cache(maxsize=2)
def _uploads(rom):
    table = snes_to_pc(TABLE)
    starts = (int.from_bytes(rom[table + 3 * n:table + 3 * n + 3], "little") for n in range(COUNT))
    return {u.number: u for u in read_uploads(rom, TABLE, {TABLE + 3 * n: TABLE + (start & 0xFF0000) + (start & 0x7FFF) for n, start in enumerate(starts) if start})}


def sound_ram(rom, uploads):
    ram = bytearray(0x10000)
    for number in uploads:
        for block in _uploads(rom)[number].blocks:
            ram[block.aram:block.aram + len(block.data)] = block.data
    return bytes(ram)


def driver_code(rom):
    layout = load_project_hints(ROOT).sound[0]
    block = next(block for block in _uploads(rom)[0].blocks if block.aram == layout.driver.at)
    return set(spc_trace(block.data, block.aram, layout.driver.entries, layout.driver.code_tables).instrs)


def _play_song(job):
    library, number, ticks, seed = job
    rom = load_rom(rom_path())
    rolls = random.Random(seed)
    check = SoundCheck(library)
    song = SONG_UPLOADS[number % len(SONG_UPLOADS)]
    extra = EFFECT_UPLOADS[number % len(EFFECT_UPLOADS)]
    whole = sound_ram(rom, (0, 1, 2, extra, song))
    check.load(whole)
    check.start()
    check.command(PLAY_AGAIN)
    for _ in range(ticks):
        check.tick()
    for turn in range(ticks // 8):
        if turn % 64 == 0:
            check.load(whole)
            check.start()
            check.command(PLAY_AGAIN)
        command = rolls.choice((rolls.randrange(0x80), rolls.randrange(0xF0, 0x100)))
        if command not in UPLOAD_COMMANDS:
            check.command(command, *(rolls.choice((0, rolls.randrange(256))) for _ in range(3)))
        if turn % 4 == 3:
            check.poke(rolls.choice(VOICE_STATE), rolls.randrange(256))
        for _ in range(rolls.randrange(1, 12)):
            if not check.tick():
                check.load(whole)
                check.start()
    return check.results(), check.reached()


def _play_movie(job):
    library, movie = job
    check = SoundCheck(library)
    check.play(load_rom(rom_path()), ((step.buttons, step.pokes) for step in load_movie(MOVIES / f"{movie}.txt").steps))
    return check.results(), check.reached()


def merge(parts):
    found = {}
    for results in parts:
        for kind, one in results.items():
            old = found.setdefault(kind, SoundResult(0, 0, 0, ""))
            old.same += one.same
            old.different += one.different
            old.outside += one.outside
            old.message = old.message or one.message
    return found


def main(argv=None):
    parser = argparse.ArgumentParser(prog="port_sound")
    parser.add_argument("--movies", nargs="*", default=["attract", "ending"])
    parser.add_argument("--ticks", type=int, default=20000)
    parser.add_argument("--songs", type=int, default=len(SONG_UPLOADS))
    parser.add_argument("--jobs", type=int, default=4)
    options = parser.parse_args(argv)
    library = build_sound(Path(ROOT) / "build" / "port" / "sound", SOURCES)
    with ProcessPoolExecutor(options.jobs) as pool:
        songs = pool.map(_play_song, [(library, n, options.ticks, n + 1) for n in range(options.songs)])
        movies = pool.map(_play_movie, [(library, movie) for movie in options.movies])
        parts = [*songs, *movies]
    results = merge(part[0] for part in parts)
    code = driver_code(load_rom(rom_path()))
    left = sorted(code - set().union(*(part[1] for part in parts)))
    for kind, one in results.items():
        print(f"{'WRONG' if one.different else 'right'} {kind}: {one.same} same, {one.different} different, {one.outside} left the code {one.message}")
    print(f"{len(code) - len(left)} of {len(code)} instructions reached; not reached {' '.join(f'{at:04X}' for at in left[:40])}")
    return 0 if all(one.same and not one.different for one in results.values()) else 1


if __name__ == "__main__":
    sys.exit(main())
