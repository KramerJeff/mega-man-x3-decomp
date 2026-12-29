import argparse
import os
import sys
import zlib
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

from tools.console import Console
from tools.movie import OutOfStep, load_movie
from tools.rom import load_rom, rom_path

ROOT = Path(__file__).resolve().parent.parent
MOVIES = ROOT / "movies"
FACTS = ROOT / "build" / "facts"
STATES = ROOT / "build" / "states"
STEPS_PER_STATE = 5000


class StatesDiffer(Exception):
    pass


def saved_states(folder):
    return sorted((int(path.stem), path) for path in Path(folder).glob("*.state"))


def _save(console, folder, at):
    (folder / f"{at:06d}.state").write_bytes(zlib.compress(console.save(), 1))


def play_whole(rom, path, states, facts, every=STEPS_PER_STATE, tell=lambda at, total: None):
    movie = load_movie(path)
    total = len(movie.steps)
    for folder in (states, facts):
        folder.mkdir(parents=True, exist_ok=True)
    for _, old in saved_states(states):
        old.unlink()
    console = Console(rom, facts=True)
    try:
        console.start_steps()
        _save(console, states, 0)
        for first in range(0, total, every):
            last = min(first + every, total)
            movie.play_part(console, first, last)
            _save(console, states, last)
            tell(last, total)
        console.write_facts(facts / f"{Path(path).stem}.log")
    finally:
        console.close()
    return total


def _play_part(rom, path, start, end, log):
    first, state = start
    last, wanted = end
    console = Console(rom, facts=True)
    try:
        console.start_steps()
        console.load(zlib.decompress(state.read_bytes()))
        load_movie(path).play_part(console, first, last)
        if console.save() != zlib.decompress(wanted.read_bytes()):
            raise StatesDiffer(f"steps {first} to {last} do not end where the whole run did")
        console.write_facts(log)
    finally:
        console.close()
    return last


def play_parts(rom, path, states, facts, workers=None, tell=lambda at, total: None):
    saved = saved_states(states)
    total = len(load_movie(path).steps)
    if not saved or saved[0][0] != 0 or saved[-1][0] != total:
        raise FileNotFoundError(f"no saved states for all of {path}; run it once without --parts")
    facts.mkdir(parents=True, exist_ok=True)
    name = Path(path).stem
    with ProcessPoolExecutor(workers or max(1, (os.cpu_count() or 2) - 2)) as pool:
        jobs = [
            pool.submit(_play_part, rom, path, start, end, facts / f"{name}.{start[0]:06d}.log")
            for start, end in zip(saved, saved[1:])
        ]
        try:
            for job in jobs:
                tell(job.result(), total)
        except BaseException:
            pool.shutdown(cancel_futures=True)
            raise
    return total


def _tell(at, total):
    print(f"step {at} of {total}", flush=True)


def main(argv=None):
    parser = argparse.ArgumentParser(prog="play_tas")
    parser.add_argument("name")
    parser.add_argument("--parts", action="store_true")
    options = parser.parse_args(argv)
    play = play_parts if options.parts else play_whole
    try:
        total = play(load_rom(rom_path()), MOVIES / f"{options.name}.txt", STATES / options.name, FACTS, tell=_tell)
    except (OutOfStep, StatesDiffer, FileNotFoundError, RuntimeError) as error:
        print(f"{options.name}: {error}")
        return 1
    print(f"{options.name}: all {total} steps match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
