import argparse
import random
import struct
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import yaml

from tools.console import Console, button_mask
from tools.explore import CAMERA_BOUNDS, CAMERA_X, CAMERA_Y, ENEMIES, ENEMY_HEALTH, HEALTH, LEVEL, MAX_HEALTH, MODE, PLAYER_X, PLAYER_Y
from tools.movie import Recorder
from tools.rom import load_rom, rom_path
from tools.stages import FULL_WEAPON, KIT_HEALTH, OPENING_DONE, RIDES_AND_CHIPS, UPGRADES, WEAPONS, mode, start_game

ROOT = Path(__file__).resolve().parent.parent
SCENES = ROOT / "config" / "scenes.yaml"
MOVIES = ROOT / "movies"
CHECKPOINT = 0x1FB5
PADS = ("left", "right", "left+b", "right+b", "b", "y", "left+y", "right+y", "left+a", "right+a", "up", "x")
SHORTEST, LONGEST = 4, 40
CHARGES = ("y", "left+y", "right+y")
CHARGE_SHORTEST, CHARGE_LONGEST = 100, 180
SWITCH = 6
VEHICLE, VEHICLE_BYTES, RIDE_KIND = 0x0CC8, 0x50, 0x0D13
SETTLE = 60
HIGH_BIT = 0x80


def load_scenes(path=SCENES):
    return yaml.safe_load(path.read_text(encoding="utf-8"))


def _word(ram, at):
    return struct.unpack_from("<H", ram, at)[0]


def _poke_word(recorder, at, value):
    for i, byte in enumerate(struct.pack("<H", value & 0xFFFF)):
        recorder.poke(at + i, byte)


def _fight(recorder, count, dice):
    while count:
        turn = min(count, dice.randint(SHORTEST, LONGEST))
        recorder.run(turn, button_mask(dice.choice(PADS)))
        count -= turn


def _fight_armed(recorder, count, dice):
    while count:
        turn = min(count, dice.randint(CHARGE_LONGEST, 2 * CHARGE_LONGEST))
        charge = min(turn, dice.randint(CHARGE_SHORTEST, CHARGE_LONGEST))
        recorder.run(charge, button_mask(dice.choice(CHARGES)))
        switch = min(turn - charge, SWITCH) if dice.random() < 0.5 else 0
        recorder.run(switch, button_mask("r"))
        _fight(recorder, turn - charge - switch, dice)
        count -= turn


def _place(recorder, slot, count, step, values):
    ram = recorder.console.ram
    x, y = _word(ram, PLAYER_X) + step.get("dx", 0), _word(ram, PLAYER_Y) + step.get("dy", 0)
    for offset in range(count):
        recorder.poke(slot + offset, 0)
    for at, value in values.items():
        recorder.poke(at, value)
    _poke_word(recorder, slot + 5, x)
    _poke_word(recorder, slot + 8, y)
    recorder.poke(slot, 1)


def _spawn(recorder, step):
    slot = next(slot for slot in ENEMIES if not recorder.console.ram[slot])
    _place(recorder, slot, ENEMIES.step, step, {slot + 0x0A: step["spawn"], slot + 0x0B: step.get("param", 0)})


def _weaken(recorder):
    ram = recorder.console.ram
    for slot in ENEMIES:
        if ram[slot] and ram[slot + ENEMY_HEALTH] & ~HIGH_BIT:
            recorder.poke(slot + ENEMY_HEALTH, 1)


def _go(recorder, x, y):
    for at, value in CAMERA_BOUNDS:
        _poke_word(recorder, at, value)
    for at, value in ((PLAYER_X, x), (PLAYER_Y, y), (CAMERA_X, max(0, x - 0x80)), (CAMERA_Y, max(0, y - 0x80))):
        _poke_word(recorder, at, value)
    recorder.run(1)


def _expect(recorder, wanted):
    for at, value in wanted.items():
        found = recorder.console.ram[at]
        assert found == value, f"${at:04X} is {found:02X}, not {value:02X}"
        recorder.lines.append(f"expect {at:04X} {value:02X}")


def run_steps(recorder, steps, seed):
    dice = random.Random(seed)
    for step in steps:
        match step:
            case "weak":
                _weaken(recorder)
            case {"fight": count}:
                _fight(recorder, count, dice)
            case {"armed": count}:
                _fight_armed(recorder, count, dice)
            case {"wait": count}:
                recorder.run(count)
            case {"press": names, "for": count}:
                recorder.run(count, button_mask(names))
            case {"poke": values}:
                for at, value in values.items():
                    recorder.poke(at, value)
            case {"hold": values}:
                for at, value in values.items():
                    recorder.hold(at, value)
            case {"expect": wanted}:
                _expect(recorder, wanted)
            case {"go": [x, y]}:
                _go(recorder, x, y)
            case {"ride": kind}:
                _place(recorder, VEHICLE, VEHICLE_BYTES, step, {RIDE_KIND: kind})
            case {"spawn": _}:
                _spawn(recorder, step)
            case _:
                raise ValueError(f"unknown step: {step}")


def equip(recorder, scene):
    kit = {MAX_HEALTH: KIT_HEALTH, UPGRADES: 0xFF, OPENING_DONE: 1, RIDES_AND_CHIPS: 0x0F} | scene.get("poke", {})
    for at, value in kit.items():
        recorder.poke(at, value)
    for at in WEAPONS if scene.get("weapons", True) else ():
        recorder.hold(at, FULL_WEAPON)
    recorder.hold(HEALTH, KIT_HEALTH)


def enter_scene(recorder, scene):
    start_game(recorder)
    recorder.poke(LEVEL, scene["stage"])
    recorder.hold(CHECKPOINT, scene.get("checkpoint", 0))
    recorder.until(lambda ram: mode(ram)[:2] == b"\x02\x04" and ram[MODE + 2] != 0)
    recorder.release()
    recorder.poke(CHECKPOINT, scene.get("checkpoint", 0))
    equip(recorder, scene)
    recorder.until(lambda ram: mode(ram) == b"\x02\x04\x04")
    recorder.run(SETTLE)


def make_movie(scene):
    console = Console(load_rom(rom_path()))
    recorder = Recorder(console)
    try:
        enter_scene(recorder, scene)
        run_steps(recorder, scene["steps"], scene.get("seed", 1))
        live = [f"{console.ram[slot + 0x0A]:02X}" for slot in ENEMIES if console.ram[slot]]
    finally:
        console.close()
    path = MOVIES / f"scene_{scene['name']}.txt"
    path.write_text("\n".join(recorder.lines) + "\n", encoding="ascii", newline="\n")
    return f"{path.stem}: enemies at the end {' '.join(live) or 'none'}"


def main(argv=None):
    parser = argparse.ArgumentParser(prog="scenes")
    parser.add_argument("names", nargs="*")
    parser.add_argument("--jobs", type=int, default=4)
    options = parser.parse_args(argv)
    scenes = [scene for scene in load_scenes() if not options.names or scene["name"] in options.names]
    with ProcessPoolExecutor(options.jobs) as pool:
        for text in pool.map(make_movie, scenes):
            print(text, flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
