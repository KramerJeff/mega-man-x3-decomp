import pytest

from tools.port_sound import KINDS, SoundCheck, build_sound, sound_ram
from tools.rom import load_rom, rom_path

pytestmark = pytest.mark.real_rom

EMPTY = '''#include "sound.h"
void sound_start(Sound *s) { (void)s; }
void sound_tick(Sound *s) { (void)s; }
bool sound_command(Sound *s, uint8_t command) { (void)s; (void)command; return false; }
bool sound_receive(Sound *s) { (void)s; return false; }
'''


@pytest.fixture(scope="module")
def empty(tmp_path_factory):
    folder = tmp_path_factory.mktemp("sound")
    (folder / "src").mkdir()
    (folder / "src" / "sound.c").write_text(EMPTY)
    return build_sound(folder / "out", folder / "src")


@pytest.fixture(scope="module")
def rom():
    return load_rom(rom_path())


def test_sound_ram_holds_the_driver_and_the_uploads(rom):
    ram = sound_ram(rom, (0, 1, 2, 0x11))
    assert ram[0x02C0:0x02C4] == bytes([0x20, 0xCD, 0xCF, 0xBD])
    assert ram[0x1870] == 128
    assert any(ram[0x0DD0:0x0DE0])


def test_an_empty_driver_is_wrong_in_every_part(empty, rom):
    check = SoundCheck(empty)
    check.load(sound_ram(rom, (0, 1, 2, 0x11)))
    check.start()
    check.command(0xFB)
    for _ in range(20):
        check.tick()
    found = check.results()
    assert found["start"].different == 1
    assert found["command"].different == 1
    assert found["tick"].different == 20
    assert "chip write" in found["tick"].message


def test_a_game_that_plays_checks_uploads(empty, rom):
    check = SoundCheck(empty)
    check.play(rom, [(0, ())] * 900)
    found = check.results()
    assert found["start"].different > 0
    assert found["tick"].different > 100
    assert found["upload"].different > 0
    assert list(found) == list(KINDS)


def test_the_reached_code_is_reported(empty, rom):
    check = SoundCheck(empty)
    check.load(sound_ram(rom, (0, 1, 2)))
    check.start()
    assert 0x02C0 in check.reached()
    assert 0x0308 not in check.reached()


def test_a_command_for_an_empty_effect_still_answers(empty, rom):
    check = SoundCheck(empty)
    check.load(sound_ram(rom, (0, 1, 2)))
    check.start()
    check.command(0x64)
    assert "answer 0 of 2" in check.results()["command"].message


def test_a_track_that_points_at_the_registers_is_not_counted(empty, rom):
    check = SoundCheck(empty)
    check.load(sound_ram(rom, (0, 1, 2, 0x11)))
    check.start()
    check.command(0xFB)
    check.poke(0x07, 0xF3)
    check.poke(0x0F, 0x00)
    for _ in range(4):
        check.tick()
    assert check.results()["tick"].outside > 0


def test_a_track_below_the_songs_is_not_counted(empty, rom):
    check = SoundCheck(empty)
    check.load(sound_ram(rom, (0, 1, 2, 0x11)))
    check.start()
    check.command(0xFB)
    check.poke(0x07, 0x90)
    check.poke(0x0F, 0x00)
    check.tick()
    assert check.results()["tick"].outside == 1
