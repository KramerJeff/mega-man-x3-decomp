import argparse
import ctypes
import hashlib
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

from tools.host import HOST_DIR, LAKESNES, LAKESNES_FILES, find_clang
from tools.console import PLAYED
from tools.movie import Step, load_movie
from tools.port import PORT, compile_all, find_ported, generate, link, run, source_files
from tools.port_chip import chip_jobs, find_jobs, write_chip_registry
from tools.port_project import load_project
from tools.rom import ROOT, load_rom, rom_path

PLAY = PORT / "play"
WINDOW = PORT / "window"
WINDOW_LIBRARIES = ("user32", "gdi32", "winmm")
MOVIES = Path(ROOT) / "movies"
FOLDER = Path(ROOT) / "build" / "port" / "play"
WRAM_STAGE = 0x1FAE
STEPS_PER_REPORT = 10000


def _compile_play(folder, sources, chip_sources, routines, names, jobs):
    folder = Path(folder)
    made = folder / "gen"
    objects = folder / "obj"
    objects.mkdir(parents=True, exist_ok=True)
    game = [*source_files(sources), PLAY / "tasks.c"]
    generate(made, routines, names, find_ported(game))
    write_chip_registry(made, find_jobs(chip_sources), {job.name: job.address for job in jobs})
    clang = find_clang()
    includes = [PORT / "include", PORT / "host", PORT / "chip", PORT / "src", PLAY, HOST_DIR, made]
    flags = ["-std=c11", "-O2", "-D_CRT_SECURE_NO_WARNINGS", *(f"-I{path}" for path in includes), "-isystem", str(LAKESNES)]
    strict = ["-Wall", "-Wextra", "-Werror"]
    apart = ["-Dcx4_run=chip_run"]
    headers = [path for folder in includes for path in folder.glob("*.h")] + list((PORT / "src").rglob("*.h"))
    port = [*game, *source_files(chip_sources), *source_files(PORT / "sound"), *made.glob("*.c"), PLAY / "c_side.c"]
    work = [(path, objects / f"port_{hashlib.sha1(str(path.resolve()).encode()).hexdigest()[:12]}.o", strict, headers) for path in port]
    work += [(path, objects / f"play_{path.stem}.o", [*strict, *apart], headers) for path in PLAY.glob("*.c") if path.stem not in ("tasks", "c_side")]
    work += [(path, objects / f"core_{path.stem}.o", ["-w", *apart], []) for path in HOST_DIR.glob("*.c") if path.stem != "api"]
    work += [(LAKESNES / f"{name}.c", objects / f"snes_{name}.o", ["-w"], []) for name in LAKESNES_FILES]
    work += [(path, objects / f"window_{path.stem}.o", strict, headers) for path in source_files(WINDOW)]
    compile_all(clang, flags, work)
    outs = [job[1] for job in work]
    shared = [out for out in outs if not out.name.startswith("window_")]
    return clang, outs, shared


def build_play(folder, sources, chip_sources, routines, names, jobs):
    clang, _, shared = _compile_play(folder, sources, chip_sources, routines, names, jobs)
    library = Path(folder) / "play.dll"
    link(clang, library, shared, PLAY / "play.def")
    return library


def build_program(folder, sources, chip_sources, routines, names, jobs):
    clang, outs, _ = _compile_play(folder, sources, chip_sources, routines, names, jobs)
    program = Path(folder) / "mmx3.exe"
    listed = program.with_name("program.rsp")
    listed.write_text("\n".join(f'"{out.as_posix()}"' for out in sorted(outs)))
    run([clang, "-o", str(program), f"@{listed}", *(f"-l{name}" for name in WINDOW_LIBRARIES)])
    return program


class Play:
    def __init__(self, library, rom, verify=True):
        self.lib = lib = ctypes.CDLL(str(library))
        self.rom = rom
        lib.play_new.restype = lib.play_ram.restype = ctypes.c_void_p
        lib.play_message.restype = ctypes.c_char_p
        lib.play_frame.restype = lib.play_step.restype = lib.play_is_c_sound.restype = ctypes.c_bool
        lib.play_sound.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_int16), ctypes.c_uint32]
        lib.play_new.argtypes = [ctypes.c_char_p, ctypes.c_uint32, ctypes.c_bool]
        lib.play_frame.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_bool]
        lib.play_step.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_bool]
        lib.play_ram.argtypes = [ctypes.c_void_p, ctypes.c_bool]
        for name in ("free", "message", "is_c_sound"):
            getattr(lib, f"play_{name}").argtypes = [ctypes.c_void_p]
        self.play = lib.play_new(rom, len(rom), verify)
        sides = (False, True) if verify else (False,)
        self.rams = [(ctypes.c_uint8 * 0x20000).from_address(lib.play_ram(self.play, side)) for side in sides]

    @property
    def message(self):
        return self.lib.play_message(self.play).decode()

    @property
    def is_c_sound(self):
        return self.lib.play_is_c_sound(self.play)

    def sound(self, count):
        samples = (ctypes.c_int16 * (2 * count))()
        self.lib.play_sound(self.play, samples, count)
        return list(samples)

    def frame(self, buttons=0, pokes=()):
        for address, value in pokes:
            for ram in self.rams:
                ram[address] = value
        return self.lib.play_frame(self.play, buttons, False)

    def step(self, buttons=0, kind=PLAYED, cut=0):
        return self.lib.play_step(self.play, buttons, kind, cut, False)

    def unexpected(self, expects):
        for address, value in expects:
            for ram in self.rams:
                if ram[address] != value:
                    return f"${address:04X} is {ram[address]:02X}, not {value:02X}"
        return ""


def hold_stage(steps):
    found = next(((n, poke) for n, step in enumerate(steps) for poke in step.pokes if poke[0] == WRAM_STAGE), None)
    if found is None:
        return steps
    first, poke = found
    return [Step(step.buttons, (*step.pokes, poke)) for step in steps[:first]] + steps[first:]


def verify(library, rom, steps):
    play = Play(library, rom)
    frames = 0
    for buttons, pokes in steps:
        if not play.frame(buttons, pokes):
            break
        frames += 1
    return frames, play.message


def verify_steps(library, rom, movie, tell=lambda at: None):
    play = Play(library, rom)
    for number, step in enumerate(movie.steps):
        if number % STEPS_PER_REPORT == 0:
            tell(number)
        wrong = play.unexpected(step.expects)
        if wrong or not play.step(step.buttons, step.kind, step.cut):
            return number, wrong or play.message
    return len(movie.steps), ""


def movie_names():
    return sorted((path.stem for path in MOVIES.glob("*.txt")), key=lambda name: (not name.startswith("tas_"), name))


def _verify_movie(job):
    library, movie = job
    loaded = load_movie(MOVIES / f"{movie}.txt")
    if loaded.is_steps:
        tell = lambda at: print(f"{movie}: step {at} of {len(loaded.steps)}", flush=True)
        return movie, len(loaded.steps), *verify_steps(library, load_rom(rom_path()), loaded, tell)
    steps = [(step.buttons, step.pokes) for step in hold_stage(loaded.steps)]
    return movie, len(steps), *verify(library, load_rom(rom_path()), steps)


def main(argv=None):
    parser = argparse.ArgumentParser(prog="play_port")
    parser.add_argument("--movies", nargs="+", default=movie_names())
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--build", action="store_true", help="only build mmx3.exe")
    options = parser.parse_args(argv)
    project = load_project()
    if options.build:
        print(build_program(FOLDER, PORT / "src", PORT / "cx4", project.routines, project.names, chip_jobs()))
        return 0
    library = build_play(FOLDER, PORT / "src", PORT / "cx4", project.routines, project.names, chip_jobs())
    good = True
    with ProcessPoolExecutor(options.jobs) as pool:
        for movie, length, frames, message in pool.map(_verify_movie, [(library, movie) for movie in options.movies]):
            good = good and not message
            print(f"{'WRONG' if message else 'right'} {movie}: {frames} of {length} frames match{message}", flush=True)
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
