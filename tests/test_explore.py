import random

from tools.explore import LEVEL, LIVES, MAX_HEALTH, Archive, Cell, best_cell, macro, place, spread


def test_macros_are_button_lists_without_opposites():
    dice = random.Random(1)
    for _ in range(300):
        buttons = macro(dice)
        assert 1 <= len(buttons) <= 120
        for mask in buttons:
            assert mask & 0xC0 != 0xC0
            assert mask & 0x30 != 0x30
            assert not mask & 0x0C


def test_archive_keeps_the_first_way_into_a_cell():
    archive = Archive()
    start = archive.add(("a",), b"s0", None, [])
    assert archive.add(("b",), b"s1", start, [1, 1]) is not None
    assert archive.add(("b",), b"s2", start, [2]) is None
    assert archive.cells[("b",)].state == b"s1"


def test_path_joins_the_inputs_back_to_the_start():
    archive = Archive()
    a = archive.add(("a",), b"", None, [])
    b = archive.add(("b",), b"", a, [1, 2])
    c = archive.add(("c",), b"", b, [3])
    assert archive.path(c) == [1, 2, 3]


def test_picks_prefer_cells_tried_less():
    archive = Archive()
    archive.add(("old",), b"", None, [])
    archive.cells[("old",)].tries = 1000
    archive.add(("new",), b"", None, [])
    dice = random.Random(2)
    picked = [archive.pick(dice).key for _ in range(200)]
    assert picked.count(("new",)) > 150


def test_picks_favour_new_cells():
    archive = Archive()
    for i in range(50):
        archive.add((i,), b"", None, [])
    dice = random.Random(3)
    assert sum(archive.pick(dice).key[0] for _ in range(300)) / 300 > 30


def test_spread_shares_work():
    assert spread(range(5), 2) == [[0, 2, 4], [1, 3]]
    assert Cell(("a",), b"", None, []).tries == 0


def ram_with(mode, **values):
    ram = bytearray(0x20000)
    ram[0xD0:0xD4] = bytes.fromhex(mode)
    for address, value in values.items():
        ram[int(address[1:], 16)] = value
    return ram


def test_place_is_the_mode_outside_play():
    assert place(ram_with("02020000", _1FAE=3)) == ("02020000", 3)


def test_place_in_play_has_position_and_toughest_enemy():
    ram = ram_with("02040400", _1FAE=3, _9DE=1, _9E0=0x90, _D18=1, _D3F=0x1F, _D58=1, _D7F=5, _D98=0, _DBF=0x7F)
    assert place(ram) == ("02040400", 3, 4, 2, 7)


def test_small_enemies_do_not_count():
    assert place(ram_with("02040400", _D18=1, _D3F=7))[4] == 0


def test_dying_is_not_a_place():
    assert place(ram_with("02040600")) is None
    assert place(ram_with("020A0000")) is None


def test_best_cell_is_a_finished_stage_or_the_newest():
    archive = Archive()
    archive.add(("02040400", 3, 1, 1, 0), b"", None, [])
    archive.add(("02040A00", 3, 9, 9, 0), b"", None, [])
    archive.add(("02040400", 3, 2, 1, 0), b"", None, [])
    assert best_cell(archive, 3).key[0] == "02040A00"
    del archive.cells[("02040A00", 3, 9, 9, 0)]
    assert best_cell(archive, 3).key[2] == 2
    archive.add(("02020000", 4), b"", None, [])
    archive.add(("02040400", 3, 3, 1, 0), b"", None, [])
    assert best_cell(archive, 3).key == ("02020000", 4)


def test_addresses_are_x3s():
    assert (LEVEL, LIVES, MAX_HEALTH) == (0x1FAE, 0x1FB4, 0x1FD2)
