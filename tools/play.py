import argparse
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from typing import NamedTuple

from tools.console import Console
from tools.movie import load_movie
from tools.rom import load_rom, rom_path

FOLDER = Path(__file__).resolve().parent.parent / "build" / "facts"
MODE = 0xD0
LEVEL = 0x1FAE


class Played(NamedTuple):
    name: str
    frames: int
    ram: bytes


def play(rom, path, folder):
    console = Console(rom, facts=True)
    try:
        frames = load_movie(path).play(console)
        console.write_facts(Path(folder) / f"{Path(path).stem}.log")
        return Played(Path(path).stem, frames, bytes(console.ram))
    finally:
        console.close()


def _play_game(path):
    return play(load_rom(rom_path()), path, FOLDER)


def main(argv=None):
    parser = argparse.ArgumentParser(prog="play")
    parser.add_argument("movies", nargs="+")
    options = parser.parse_args(argv)
    FOLDER.mkdir(parents=True, exist_ok=True)
    with ProcessPoolExecutor() as pool:
        for name, frames, ram in pool.map(_play_game, options.movies):
            print(f"{name}: {frames} frames, mode {ram[MODE:MODE + 4].hex(' ')}, level {ram[LEVEL]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
