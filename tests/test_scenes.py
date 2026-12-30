import pytest

from tools.console import button_mask
from tools.movie import Recorder, parse_movie
from tools.scenes import ENEMIES, equip, load_scenes, run_steps


class FakeConsole:
    def __init__(self):
        self.ram = bytearray(0x20000)
        self.frames = []

    def frame(self, buttons, draw):
        self.frames.append((buttons, bytes(self.ram[:0x2000])))


@pytest.fixture
def recorder():
    return Recorder(FakeConsole())


def test_a_fight_lasts_as_long_as_asked_and_is_the_same_each_time(recorder):
    run_steps(recorder, [{"fight": 100}], seed=3)
    again = Recorder(FakeConsole())
    run_steps(again, [{"fight": 100}], seed=3)
    assert len(recorder.console.frames) == 100
    assert recorder.lines == again.lines


def test_the_lines_play_the_same_frames(recorder):
    run_steps(recorder, [{"fight": 50}, {"press": "right", "for": 10}, {"wait": 5}], seed=1)
    steps = parse_movie("\n".join(recorder.lines)).steps
    assert [step.buttons for step in steps] == [buttons for buttons, _ in recorder.console.frames]


def test_an_enemy_is_put_beside_the_player(recorder):
    recorder.console.ram[0x09DD:0x09DF] = b"\x34\x12"
    recorder.console.ram[0x09E0:0x09E2] = b"\x00\x02"
    recorder.console.ram[ENEMIES[0]] = 1
    run_steps(recorder, [{"spawn": 0x4A, "param": 2, "dx": 0x20, "dy": -0x10}, {"wait": 1}], seed=1)
    ram, slot = recorder.console.frames[0][1], ENEMIES[1]
    assert (ram[slot], ram[slot + 1], ram[slot + 0x0A], ram[slot + 0x0B]) == (1, 0, 0x4A, 2)
    assert ram[slot + 5 : slot + 7] == b"\x54\x12"
    assert ram[slot + 8 : slot + 10] == b"\xF0\x01"


def test_weak_leaves_one_point_to_every_live_enemy_that_has_health(recorder):
    ram = recorder.console.ram
    ram[ENEMIES[0]], ram[ENEMIES[0] + 0x27] = 1, 0x20
    ram[ENEMIES[1]], ram[ENEMIES[1] + 0x27] = 1, 0
    ram[ENEMIES[2] + 0x27] = 0x20
    run_steps(recorder, ["weak", {"wait": 1}], seed=1)
    assert [ram[slot + 0x27] for slot in ENEMIES[:3]] == [1, 0, 0x20]


def test_go_moves_the_player_and_the_camera(recorder):
    run_steps(recorder, [{"go": [0x8A0, 0x280]}], seed=1)
    ram = recorder.console.frames[-1][1]
    assert ram[0x09DD:0x09DF] == b"\xA0\x08"
    assert ram[0x1E5D:0x1E5F] == b"\x20\x08"


def test_an_expect_that_does_not_hold_stops_the_scene(recorder):
    with pytest.raises(AssertionError, match="1234"):
        run_steps(recorder, [{"expect": {0x1234: 5}}], seed=1)


def test_an_expect_is_written_to_the_movie(recorder):
    run_steps(recorder, [{"poke": {0x1234: 5}}, {"expect": {0x1234: 5}}, {"wait": 1}], seed=1)
    assert "expect 1234 05" in recorder.lines


@pytest.mark.parametrize("scene, energy", [({}, 0x5C), ({"weapons": False}, 0)])
def test_a_scene_can_leave_the_weapons_out(recorder, scene, energy):
    equip(recorder, scene)
    recorder.run(1)
    ram = recorder.console.frames[-1][1]
    assert (ram[0x1FBC], ram[0x1FCA], ram[0x1FD1]) == (energy, energy, 0xFF)


def test_an_unknown_step_is_refused(recorder):
    with pytest.raises(ValueError, match="jump"):
        run_steps(recorder, [{"jump": 1}], seed=1)


def test_the_scenes_of_the_project_have_names_of_their_own():
    names = [scene["name"] for scene in load_scenes()]
    assert len(names) == len(set(names)) > 0


def test_an_armed_fight_changes_weapons_and_charges_shots(recorder):
    run_steps(recorder, [{"armed": 2000}], seed=1)
    lines = [line.split() for line in recorder.lines]
    assert len(recorder.console.frames) == 2000
    assert any(line[:2] == ["press", "r"] for line in lines)
    assert any("y" in line[1].split("+") and int(line[2]) >= 100 for line in lines if line[0] == "press")


def test_a_ride_armour_is_put_under_the_player(recorder):
    recorder.console.ram[0x09DD:0x09DF] = b"\x34\x12"
    recorder.console.ram[0x09E0:0x09E2] = b"\x00\x02"
    run_steps(recorder, [{"ride": 2}, {"wait": 1}], seed=1)
    ram = recorder.console.frames[0][1]
    assert (ram[0x0CC8], ram[0x0CC9], ram[0x0CD2], ram[0x0D13]) == (1, 0, 0, 2)
    assert (ram[0x0CCD:0x0CCF], ram[0x0CD0:0x0CD2]) == (b"\x34\x12", b"\x00\x02")
