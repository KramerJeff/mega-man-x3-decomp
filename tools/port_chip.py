import argparse
import ctypes
import re
import sys
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass, replace
from pathlib import Path

from tools.host import HOST_DIR, LAKESNES, LAKESNES_FILES, find_clang
from tools.movie import load_movie
from tools.play_shifted import frame_movies
from tools.port import PORT, compile_all, link, source_files, write_if_new
from tools.rom import ROOT, load_rom, rom_path
from tools.symbols import load_symbols

JOB = re.compile(r"^CHIP_JOB\(\s*(\w+)\s*,\s*([^{]*?)\s*\)\s*\{", re.M)
MESSAGE_BYTES = 1024
FIRST = 0x028000
LAST = 0x029E00
SOURCES = PORT / "cx4"
MOVIES = Path(ROOT) / "movies"


@dataclass(frozen=True)
class ChipJob:
    name: str
    address: int


@dataclass
class ChipResult:
    name: str
    hits: int
    same: int
    different: int
    endless: int
    tried: int
    message: str


@dataclass(frozen=True)
class ChipLibrary:
    path: Path
    names: list


def find_jobs(sources):
    found = {}
    for path in source_files(sources):
        for name, outputs in JOB.findall(path.read_text(encoding="utf-8")):
            if name in found:
                raise ValueError(f"{name} is written twice; the second is in {path.name}")
            found[name] = outputs
    return found


def write_chip_registry(made, found, places):
    names = sorted(found)
    write_if_new(made / "chip_jobs.h", "".join(f"void {name}(Chip *c);\n" for name in names))
    rows = ['#include "chip_registry.h"\n', "const ChipEntry chip_registry[] = {"]
    rows += [f"{{0x{places[name]:06X}u, {found[name]}, {name}}}," for name in names]
    rows += ["{0}};" if not names else "};", f"const uint32_t chip_registry_count = {len(names)}u;"]
    write_if_new(made / "chip_registry.c", "\n".join(rows) + "\n")
    return names


def build_chip(folder, sources, jobs):
    folder = Path(folder)
    made = folder / "gen"
    objects = folder / "obj"
    objects.mkdir(parents=True, exist_ok=True)
    found = find_jobs(sources)
    places = {job.name: job.address for job in jobs}
    unknown = sorted(set(found) - set(places))
    if unknown:
        raise ValueError(f"not a Cx4 routine of the ROM: {', '.join(unknown)}")
    names = write_chip_registry(made, found, places)
    clang = find_clang()
    flags = ["-std=c11", "-O1", "-D_CRT_SECURE_NO_WARNINGS", f"-I{PORT / 'include'}", f"-I{PORT / 'chip'}", f"-I{HOST_DIR}", f"-I{made}", "-isystem", str(LAKESNES)]
    strict = ["-Wall", "-Wextra", "-Werror"]
    headers = [*(PORT / "include").glob("chip*.h"), *(PORT / "chip").glob("*.h"), *HOST_DIR.glob("*.h"), *made.glob("*.h"), *(PORT / "cx4").rglob("*.h")]
    work = [(path, objects / f"port_{path.stem}.o", strict, headers) for path in source_files(sources)]
    work += [(path, objects / f"check_{path.stem}.o", strict, headers) for path in [*(PORT / "chip").glob("*.c"), *made.glob("*.c")]]
    work += [(path, objects / f"core_{path.stem}.o", ["-w"], []) for path in HOST_DIR.glob("*.c") if path.stem != "api"]
    work += [(LAKESNES / f"{name}.c", objects / f"snes_{name}.o", ["-w"], []) for name in LAKESNES_FILES]
    compile_all(clang, flags, work)
    library = folder / "chip.dll"
    link(clang, library, [job[1] for job in work], PORT / "chip" / "chip.def")
    return ChipLibrary(library, names)


def _load(path):
    lib = ctypes.CDLL(str(path))
    lib.chip_new.restype = ctypes.c_void_p
    lib.chip_new.argtypes = [ctypes.c_char_p] + [ctypes.c_uint32] * 4
    lib.chip_free.argtypes = [ctypes.c_void_p]
    lib.chip_work_ram.restype = ctypes.c_void_p
    lib.chip_work_ram.argtypes = [ctypes.c_void_p]
    lib.chip_frame.argtypes = [ctypes.c_void_p, ctypes.c_uint32]
    lib.chip_tally.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint32), ctypes.c_char_p]
    return lib


def run_chip_checks(library, rom, steps, limit=200, tries=0, seed=1):
    lib = _load(library.path)
    checker = lib.chip_new(rom, len(rom), limit, tries, seed)
    ram = (ctypes.c_uint8 * 0x20000).from_address(lib.chip_work_ram(checker))
    for buttons, pokes in steps:
        for address, value in pokes:
            ram[address] = value
        lib.chip_frame(checker, buttons)
    counts = (ctypes.c_uint32 * 5)()
    message = ctypes.create_string_buffer(MESSAGE_BYTES)
    results = []
    for number, name in enumerate(library.names):
        lib.chip_tally(checker, number, counts, message)
        results.append(ChipResult(name, *counts, message.value.decode()))
    lib.chip_free(checker)
    return results


def chip_jobs():
    symbols = load_symbols(str(Path(ROOT) / "symbols"))
    return [ChipJob(name, at) for at, name in sorted(symbols.rom.items()) if FIRST <= at < LAST]


def _play(job):
    library, movie, limit, tries, seed = job
    steps = ((step.buttons, step.pokes) for step in load_movie(MOVIES / f"{movie}.txt").steps)
    return run_chip_checks(library, load_rom(rom_path()), steps, limit, tries, seed)


def merge(parts):
    found = {}
    for results in parts:
        for one in results:
            if one.name not in found:
                found[one.name] = replace(one)
                continue
            old = found[one.name]
            for name in ("hits", "same", "different", "endless", "tried"):
                setattr(old, name, getattr(old, name) + getattr(one, name))
            old.message = old.message or one.message
    return found


def report(results):
    lines = []
    for name, one in sorted(results.items()):
        if one.different:
            lines.append(f"WRONG {name} ({one.different} of {one.same + one.different}): {one.message}")
        elif not one.same:
            lines.append(f"NOT RUN {name} (never ended in {one.endless} runs)")
        else:
            lines.append(f"right {name} ({one.same} runs)")
    return "\n".join(lines), all(one.same and not one.different for one in results.values())


def main(argv=None):
    parser = argparse.ArgumentParser(prog="port_chip")
    parser.add_argument("files", nargs="*", type=Path)
    parser.add_argument("--movies", nargs="+", default=[path.stem for path in frame_movies(MOVIES)])
    parser.add_argument("--limit", type=int, default=200)
    parser.add_argument("--tries", type=int, default=400)
    parser.add_argument("--jobs", type=int, default=4)
    options = parser.parse_args(argv)
    files = source_files(options.files or SOURCES)
    name = "chip" if not options.files else "chip_" + "_".join(sorted(path.stem for path in files))[:60]
    library = build_chip(Path(ROOT) / "build" / "port" / name, files, chip_jobs())
    jobs = [(library, movie, options.limit, options.tries, 7 * i + 1) for i, movie in enumerate(options.movies)]
    with ProcessPoolExecutor(options.jobs) as pool:
        text, good = report(merge(pool.map(_play, jobs)))
    print(text)
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
