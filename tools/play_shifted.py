import argparse
import hashlib
import os
import struct
import sys
import time
import zlib
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from typing import NamedTuple

from tools.console import Console
from tools.movie import load_movie
from tools.play_tas import STATES, saved_states
from tools.rom import ROOT, load_rom, rom_path
from tools.shift_build import POINTS, default_inserts, load_chains, load_points, parse_insert, shift_build

MOVIES = Path(ROOT) / "movies"
FOLDER = Path(ROOT) / "build" / "shifted"
AREAS = (("tiles", "vram"), ("colours", "cgram"), ("sprites", "oam"))
LONGEST_DELAY = 2
STEP_POINT = "code_0081A3"
TELL_EVERY = 10000
SUMS = struct.Struct("<3I")


class Difference(NamedTuple):
    frame: int
    where: str


def _sums(rom, movie, first=0, last=None, state=None):
    console = Console(rom)
    try:
        if movie.is_steps:
            console.start_steps()
        if state:
            console.load(zlib.decompress(Path(state).read_bytes()))
        for number in range(first, len(movie.steps) if last is None else last):
            movie.play_part(console, number, number + 1)
            yield tuple(zlib.crc32(getattr(console, name)) for _, name in AREAS)
    finally:
        console.close()


def frame_sums(rom, movie):
    return list(_sums(rom, movie))


def _part(job):
    rom, path, first, last, state = job
    return list(_sums(rom, load_movie(path), first, last, state))


def part_sums(rom, path, states, workers):
    jobs = [(rom, path, first, last, state) for (first, state), (last, _) in zip(states, states[1:])]
    with ProcessPoolExecutor(workers) as pool:
        return [frame for part in pool.map(_part, jobs) for frame in part]


def step_inserts(inserts):
    return {bank: STEP_POINT if bank == 0 else label for bank, label in inserts.items()}


def _is_steps(path):
    with open(path, encoding="ascii") as lines:
        return lines.readline().strip() == "steps"


def frame_movies(folder):
    return [path for path in sorted(Path(folder).glob("*.txt")) if not _is_steps(path)]


def saved_sums(rom, path, folder, states=(), workers=1):
    key = hashlib.sha1(Path(path).read_bytes()).hexdigest()[:12]
    saved = Path(folder) / f"{Path(path).stem}-{key}.sums"
    if not saved.exists():
        sums = part_sums(rom, path, states, workers) if states else frame_sums(rom, load_movie(path))
        saved.write_bytes(b"".join(SUMS.pack(*frame) for frame in sums))
    return list(SUMS.iter_unpack(saved.read_bytes()))


def compare(expected, found):
    late = 0
    first = None
    run = 0
    for frame, (ours, theirs) in enumerate(zip(expected, found), 1):
        where = next((w for (w, _), one, other in zip(AREAS, ours, theirs) if one != other), None)
        if where is None:
            late += run
            first, run = None, 0
            continue
        if theirs in expected[max(0, frame - 1 - LONGEST_DELAY) : frame + LONGEST_DELAY]:
            late += run + 1
            first, run = None, 0
            continue
        first = first or Difference(frame, where)
        run += 1
        if run > LONGEST_DELAY:
            return first, late
    return first, late


def first_difference(expected, rom, movie):
    return compare(expected, _sums(rom, movie))[0]


def _save(movie):
    saved_sums(load_rom(rom_path()), movie, FOLDER)


def _told(sums, name):
    start = time.monotonic()
    for number, frame in enumerate(sums, 1):
        if number % TELL_EVERY == 0:
            print(f"{name}: {number} after {time.monotonic() - start:.0f} s", flush=True)
        yield frame


def _play(job):
    names, shifted, movie = job
    expected = saved_sums(None, movie, FOLDER)
    return names, movie, *compare(expected, _told(_sums(Path(shifted).read_bytes(), load_movie(movie)), movie.stem))


def _names(inserts):
    return " ".join(f"{bank:02X}" + (f":{label}" if label else "") for bank, label in inserts.items())


def main(argv=None):
    parser = argparse.ArgumentParser(prog="play_shifted")
    parser.add_argument("banks", nargs="*", type=parse_insert, help="BANK or BANK:LABEL; every bank with room if none")
    parser.add_argument("--each", action="store_true", help="one ROM per bank")
    parser.add_argument("--movies", nargs="*", type=Path, help="every movie of frames if none")
    parser.add_argument("--jobs", type=int, default=6)
    options = parser.parse_args(argv)
    movies = options.movies or frame_movies(MOVIES)
    in_steps = [movie for movie in movies if _is_steps(movie)]
    in_frames = [movie for movie in movies if movie not in in_steps]
    asm = Path(ROOT) / "asm"
    chains = load_chains(POINTS)
    inserts = dict(options.banks) or default_inserts(asm, load_points(POINTS), chains)
    groups = [{bank: label} for bank, label in inserts.items()] if options.each else [inserts]
    FOLDER.mkdir(parents=True, exist_ok=True)
    jobs = []
    for number, group in enumerate(groups):
        for kind, chosen, banks in (("", in_frames, group), ("steps_", in_steps, step_inserts(group))):
            if chosen:
                path = FOLDER / f"{kind}{number:02d}.sfc"
                path.write_bytes(shift_build(asm, banks, chains))
                jobs += [(_names(banks), path, movie) for movie in chosen]
    for movie in in_steps:
        saved_sums(load_rom(rom_path()), movie, FOLDER, saved_states(STATES / movie.stem), options.jobs)
    wrong = total_late = 0
    with ProcessPoolExecutor(options.jobs) as pool:
        list(pool.map(_save, in_frames))
        for names, movie, found, late in pool.map(_play, jobs):
            total_late += late
            if late:
                print(f"{movie.stem}: {late} frames were late", flush=True)
            if found:
                wrong += 1
                shown = names if len(groups) > 1 else "all"
                print(f"{shown}: {movie.stem} frame {found.frame}: {found.where}", flush=True)
    print(f"{len(jobs) - wrong} of {len(jobs)} plays are the same, {total_late} frames late")
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
