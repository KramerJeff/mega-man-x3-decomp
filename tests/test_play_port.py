import subprocess

import pytest

from tools.console import DROPPED, LAGGED, Console
from tools.movie import Step, parse_movie
from tools.play_port import FOLDER, Play, build_play, build_program, hold_stage, verify, verify_steps
from tools.port import PORT
from tools.port_chip import chip_jobs
from tools.port_project import load_project
from tools.rom import load_rom, rom_path

pytestmark = [pytest.mark.real_rom, pytest.mark.xdist_group("play_port")]
FRAMES = 200


@pytest.fixture(scope="module")
def library():
    project = load_project()
    return build_play(FOLDER, PORT / "src", PORT / "cx4", project.routines, project.names, chip_jobs())


@pytest.fixture(scope="module")
def rom():
    return load_rom(rom_path())


def test_the_stage_is_held_from_the_first_frame():
    steps = [Step(0), Step(1, ((0x40, 2),)), Step(0, ((0x1FAE, 9), (0x41, 3)))]
    held = (0x1FAE, 9)
    assert hold_stage(steps) == [Step(0, (held,)), Step(1, ((0x40, 2), held)), Step(0, ((0x1FAE, 9), (0x41, 3)))]


def test_a_movie_that_never_picks_a_stage_is_left_alone():
    steps = [Step(0), Step(1, ((0x40, 2),))]
    assert hold_stage(steps) == steps


def test_the_c_game_starts_like_the_rom(library, rom):
    assert verify(library, rom, [(0, ())] * FRAMES) == (FRAMES, "")


def test_one_wrong_byte_is_found(library, rom):
    play = Play(library, rom)
    play.frame()
    play.rams[0][0x1D00] ^= 0xFF
    assert not play.frame()
    assert "RAM 01D00 is FF not 00" in play.message


TIMED = "steps\nwait 60\ncut 2\nwait 20\nlag start 2\nwait 5\ndrop none 1\nwait 40\npress start 3\nwait 60\n"


def test_the_c_game_keeps_the_timing_of_a_tas(library, rom):
    movie = parse_movie(TIMED)
    assert verify_steps(library, rom, movie) == (len(movie.steps), "")


def test_the_c_game_steps_like_the_emulator(library, rom):
    movie = parse_movie(TIMED)
    play, console = Play(library, rom, verify=False), Console(rom)
    try:
        console.start_steps()
        for step in movie.steps:
            assert play.step(step.buttons, step.kind, step.cut)
            console.step(step.buttons, step.kind, step.cut)
            assert bytes(play.rams[0][0x09CB:0x09D0]) == bytes(console.ram[0x09CB:0x09D0])
        assert bytes(play.rams[0][0xA8:0xC0]) == bytes(console.ram[0xA8:0xC0])
    finally:
        console.close()


@pytest.mark.parametrize("kind", [LAGGED, DROPPED])
def test_the_c_game_logic_skips_a_late_frame(library, rom, kind):
    play = Play(library, rom, verify=False)
    for _ in range(60):
        assert play.step()
    ran, interrupts = play.rams[0][0x09CB], play.rams[0][0x09CF]
    assert play.step(0, kind)
    assert (play.rams[0][0x09CB], play.rams[0][0x09CF]) == (ran, interrupts + 1)


def test_a_broken_expect_stops_the_c_game(library, rom):
    frames, message = verify_steps(library, rom, parse_movie("steps\nwait 4\nexpect 09D6 55\nwait 1\n"))
    assert frames == 4
    assert "$09D6 is 37, not 55" in message


def test_the_c_game_plays_alone(library, rom):
    alone = Play(library, rom, verify=False)
    beside = Play(library, rom)
    for _ in range(FRAMES):
        assert alone.frame()
        assert beside.frame()
    assert bytes(alone.rams[0][0xA0:0x100]) == bytes(beside.rams[0][0xA0:0x100])
    assert alone.message == ""


def test_a_routine_without_c_is_named(tmp_path_factory, rom):
    project = load_project()
    folder = tmp_path_factory.mktemp("empty")
    (folder / "src").mkdir()
    (folder / "src" / "reset.c").write_text('#include "game.h"\nROUTINE(reset) { cx4_setup(g); }\n')
    library = build_play(folder / "out", folder / "src", PORT / "cx4", project.routines, project.names, chip_jobs())
    assert "no C for the routine at $0080C1" in Play(library, rom).message


def loudness(play, frames):
    levels = []
    for _ in range(frames):
        assert play.frame()
        samples = play.sound(534)
        levels.append(sum(abs(value) for value in samples) / len(samples))
    return levels


def test_the_c_sound_driver_takes_over_from_the_boot_rom(library, rom):
    alone = Play(library, rom, verify=False)
    assert not alone.is_c_sound
    loudness(alone, FRAMES)
    assert alone.is_c_sound


def test_the_c_sound_driver_sounds_like_the_original(library, rom):
    frames = 1200
    port = loudness(Play(library, rom, verify=False), frames)
    original = loudness(Play(library, rom), frames)
    blocks = [(sum(port[at : at + 30]), sum(original[at : at + 30])) for at in range(0, frames, 30)]
    assert sum(original) > 0
    assert sum(abs(mine - other) for mine, other in blocks) < 0.1 * sum(original)


@pytest.fixture(scope="module")
def program():
    project = load_project()
    return build_program(FOLDER, PORT / "src", PORT / "cx4", project.routines, project.names, chip_jobs())


def run_program(program, *options):
    return subprocess.run([str(program), *options], capture_output=True, text=True, timeout=60)


def test_the_program_plays(program):
    done = run_program(program, str(rom_path()), "--hidden", "--frames", "60")
    assert (done.returncode, done.stdout) == (0, "60 frames played\n")


def test_the_program_compares_itself_with_the_rom(program):
    done = run_program(program, str(rom_path()), "--hidden", "--verify", "--frames", "60")
    assert (done.returncode, done.stdout) == (0, "60 frames match\n")


def test_the_program_refuses_another_file(program, tmp_path):
    other = tmp_path / "other.sfc"
    other.write_bytes(bytes(1000))
    done = run_program(program, str(other), "--hidden", "--frames", "1")
    assert done.returncode == 1
    assert "is not the Mega Man X3 (USA) ROM" in done.stderr
