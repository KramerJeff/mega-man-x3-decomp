import argparse
import pickle
import sys
import time
from pathlib import Path

from tools.console import Console, button_mask
from tools.explore import HEALTH, LEVEL, MAX_HEALTH, MODE, Explorer, best_cell
from tools.movie import Recorder, movie_lines
from tools.rom import load_rom, rom_path

ROOT = Path(__file__).resolve().parent.parent
MOVIES = ROOT / "movies"
FOLDER = ROOT / "build" / "facts"

STAGES = range(15)
WEAPONS = range(0x1FBC, 0x1FCC, 2)
FULL_WEAPON = 0x5C
UPGRADES = 0x1FD1
OPENING_DONE = 0x1FD3
RIDES_AND_CHIPS = 0x1FD7
FIRST_SUB_TANK = 0x1FB7
FIRST_HEALTH = 0x10
KIT_HEALTH = 0x20
START = button_mask("start")
TITLE_WAIT = 420
PRESS = 5
PRESS_EVERY = 60


def mode(ram):
    return bytes(ram[MODE : MODE + 3])


def is_starting(ram):
    return mode(ram)[:2] == b"\x02\x02"


def start_game(recorder):
    recorder.run(TITLE_WAIT)
    while not (recorder.reaches(is_starting, PRESS, START) or recorder.reaches(is_starting, PRESS_EVERY - PRESS)):
        pass


def enter_stage(recorder, stage, kit):
    start_game(recorder)
    recorder.poke(LEVEL, stage)
    recorder.until(lambda ram: mode(ram)[:2] == b"\x02\x04" and ram[MODE + 2] != 0)
    if kit:
        recorder.poke(MAX_HEALTH, KIT_HEALTH)
        recorder.poke(UPGRADES, 0xFF)
        recorder.poke(OPENING_DONE, 1)
        recorder.poke(RIDES_AND_CHIPS, 0x0F)
        recorder.poke(FIRST_SUB_TANK, 0x82)
        for address in WEAPONS:
            recorder.hold(address, FULL_WEAPON)
    recorder.hold(HEALTH, KIT_HEALTH if kit else FIRST_HEALTH)
    recorder.until(lambda ram: mode(ram) == b"\x02\x04\x04")


def explore_stage(stage, kit, seconds, seed):
    name = f"stage_{stage:02d}_{'kit' if kit else 'bare'}"
    console = Console(load_rom(rom_path()))
    recorder = Recorder(console)
    enter_stage(recorder, stage, kit)
    explorer = Explorer(console.save(), tuple(recorder.held.items()), seed)
    console.close()
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        explorer.round()
    best = best_cell(explorer.archive, stage)
    path = explorer.archive.path(best)
    lines = recorder.lines + list(movie_lines(path))
    (MOVIES / f"{name}.txt").write_text("\n".join(lines) + "\n", encoding="ascii", newline="\n")
    explorer.write_facts(FOLDER / f"{name}.{seed}.log")
    with open(FOLDER / f"{name}.{seed}.pickle", "wb") as file:
        pickle.dump([(cell.key, cell.state, len(explorer.archive.path(cell))) for cell in explorer.archive.cells.values()], file)
    explorer.close()
    print(f"{name}: {len(explorer.archive.cells)} places, best {best.key} after {len(path)} frames", flush=True)


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("stages", type=int, nargs="*", default=list(STAGES))
    parser.add_argument("--kit", action="store_true")
    parser.add_argument("--seconds", type=int, default=300)
    parser.add_argument("--seed", type=int, default=1)
    options = parser.parse_args(argv)
    MOVIES.mkdir(exist_ok=True)
    FOLDER.mkdir(parents=True, exist_ok=True)
    for stage in options.stages or STAGES:
        explore_stage(stage, options.kit, options.seconds, options.seed)
    return 0


if __name__ == "__main__":
    sys.exit(main())
