import pytest

from tests.test_console import console as console, tiny_rom
from tools.console import DROPPED, LAGGED, PLAYED, button_mask
from tools.facts import read_facts

RESET_CODE = "18 FB C230 A2FF02 9A E230 A981 8D0042 4CFB80"
SCHEDULER = "C210 A2FF02 9A E230 ADCE09 F0FB 9CCE09 E610 A203 208981 E611 CA D0F8 4CFB80"
LATE_CHECK = "2CCE09 3001 60 E612 4CFB80"
NMI = "48 ADCE09 F002 E613 A9FF 8DCE09 AD1942 8514 AD1042 68 40"


def scheduler_rom():
    return tiny_rom(bytes.fromhex(RESET_CODE), [
        (0x00FB, bytes.fromhex(SCHEDULER)),
        (0x0189, bytes.fromhex(LATE_CHECK)),
        (0x0300, bytes.fromhex(NMI)),
        (0x7FEA, b"\x00\x83"),
    ])


@pytest.fixture
def game(console):
    one = console(scheduler_rom())
    one.start_steps()
    return one


def test_a_played_step_runs_the_game_once(game):
    before = game.ram[0x10]
    for _ in range(3):
        game.step(0, PLAYED)
    assert game.ram[0x10] == (before + 3) & 0xFF


def test_a_dropped_step_runs_only_the_interrupt(game):
    before = game.ram[0x10], game.ram[0x13]
    game.step(0, DROPPED)
    assert (game.ram[0x10], game.ram[0x13]) == before


def test_a_lagged_step_shows_the_interrupt_an_unfinished_frame(game):
    before = game.ram[0x10], game.ram[0x13]
    game.step(0, LAGGED)
    assert (game.ram[0x10], game.ram[0x13]) == (before[0], before[1] + 1)


def test_a_cut_ends_the_frame_at_that_check(game):
    game.step(0, PLAYED, cut=2)
    assert (game.ram[0x11], game.ram[0x12]) == (1, 1)


def test_the_pad_reaches_the_game(game):
    game.step(button_mask("b"), PLAYED)
    game.step(button_mask("b"), PLAYED)
    assert game.ram[0x14] == 0x80


def test_steps_are_logged_like_frames(console, tmp_path):
    one = console(scheduler_rom(), facts=True)
    one.start_steps()
    one.step(0, PLAYED)
    one.write_facts(tmp_path / "log.txt")
    assert {0x008108, 0x008300} <= set(read_facts(tmp_path / "log.txt").ops)


def test_a_step_that_never_ends_is_an_error(console):
    one = console(tiny_rom(b"\x80\xFE"))
    with pytest.raises(RuntimeError, match="00:8000"):
        one.start_steps()


def test_the_sound_chip_runs_between_steps(console):
    nmi = "48 A9FF 8DCE09 AD4021 8515 AD4121 8516 AD1042 68 40"
    rom = bytearray(scheduler_rom())
    rom[0x0300 : 0x0300 + len(bytes.fromhex(nmi))] = bytes.fromhex(nmi)
    one = console(bytes(rom))
    one.start_steps()
    for _ in range(3):
        one.step()
    assert (one.ram[0x15], one.ram[0x16]) == (0xAA, 0xBB)
