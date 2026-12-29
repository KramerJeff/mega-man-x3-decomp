import pytest

from tests.test_console import console as console
from tools.explore import LEVEL, MODE
from tools.movie import Recorder, parse_movie
from tools.stages import FIRST_SUB_TANK, OPENING_DONE, RIDES_AND_CHIPS, STAGES, enter_stage


@pytest.mark.real_rom
@pytest.mark.parametrize("stage, kit", [(0, False), (5, True), (14, True)])
def test_enter_stage_can_be_replayed(console, rom, stage, kit):
    one = console(rom)
    recorder = Recorder(one)
    enter_stage(recorder, stage, kit)
    assert one.ram[LEVEL] == stage
    assert bytes(one.ram[MODE : MODE + 3]) == b"\x02\x04\x04"
    again = console(rom)
    parse_movie("\n".join(recorder.lines)).play(again)
    assert bytes(again.ram) == bytes(one.ram)


def test_fifteen_stages():
    assert list(STAGES) == list(range(15))


@pytest.mark.real_rom
def test_the_boss_card_loads_on_the_way_in(console, rom):
    seen = []

    class Watcher(Recorder):
        def frame(self, buttons):
            super().frame(buttons)
            seen.append(self.console.ram[LEVEL])

    enter_stage(Watcher(console(rom)), 7, False)
    assert seen.count(0x0F) > 100
    assert seen[-1] == 7


@pytest.mark.real_rom
def test_the_kit_opens_the_later_fights(console, rom):
    one = console(rom)
    enter_stage(Recorder(one), 8, True)
    assert one.ram[OPENING_DONE] == 1
    assert one.ram[RIDES_AND_CHIPS] == 0x0F
    assert one.ram[FIRST_SUB_TANK] & 0x7F == 2
