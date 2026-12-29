import pytest

from tests.helpers import make_rom
from tools.facts import Pointer
from tools.hints import DataTable, Hints
from tools.logged_pointers import LoggedPointers, find_pointers, load_pointers, merge, save_pointers
from tools.trace import Entry, trace

ROM = make_rom({
    0x8000: b"\xA9\x00\xA0\xA9\x10\xA9\xA0\x60",
    0x9000: b"\x00\xA0\x00\xB0\x85\x20\x00",
}, size=0x30000)
CODE = {0x8000: 3, 0x8003: 2, 0x8005: 2, 0x8007: 1}


def used(low, high, target, bank=(), kind="data"):
    return Pointer(kind, low, high, bank, 0x8100, target)


def found(*pointers):
    return find_pointers(ROM, pointers, CODE)


def test_word_in_data():
    assert found(used((0x9000,), (0x9001,), 0x05A000)).words == {0x9000: 0x05}


def test_mirror_banks_are_folded():
    assert found(used((0x9000,), (0x9001,), 0x85A000)).words == {0x9000: 0x05}


def test_long_pointer_in_data():
    result = found(used((0x9002,), (0x9003,), 0x05B000, (0x9004,)))
    assert (result.longs, result.words) == ({0x9002}, {})


def test_a_long_pointer_wins_over_a_word_at_the_same_place():
    result = found(used((0x9002,), (0x9003,), 0x05B000, (0x9004,)), used((0x9002,), (0x9003,), 0x05B000))
    assert (result.longs, result.words) == ({0x9002}, {})


def test_word_loaded_by_an_instruction():
    assert found(used((0x8001,), (0x8002,), 0x02A000)).loads == {0x8000: 0x02}


def test_bytes_loaded_by_two_instructions():
    assert found(used((0x8004,), (0x8006,), 0x02A010)).halves == {(0x8003, 0x8005): 0x02}


def test_the_closest_of_two_parts_is_the_pointer():
    assert found(used((0x8001, 0x9000), (0x8002, 0x9001), 0xA004)).loads == {0x8000: 0}
    assert found(used((0x9000, 0x9002), (0x9001, 0x9003), 0xB004)).words == {0x9002: 0}


def test_a_target_below_the_pointer_is_left_out():
    result = found(used((0x9002,), (0x9003,), 0xA000))
    assert (result.words, result.left_out) == ({}, 1)


def test_two_banks_for_one_word_is_an_error():
    with pytest.raises(ValueError, match=r"\$00:9000"):
        found(used((0x9000,), (0x9001,), 0x05A000), used((0x9000,), (0x9001,), 0x06A000))


def test_merge_keeps_both():
    first, second = LoggedPointers(words={1: 2, 9: 1}), LoggedPointers(words={3: 4}, longs={9}, loads={5: 6}, halves={(7, 8): 9})
    assert merge(first, second) == LoggedPointers({1: 2, 3: 4}, {9}, {5: 6}, {(7, 8): 9})


def test_file_round_trip(tmp_path):
    pointers = LoggedPointers(
        {0x9000: 5, 0x9002: 5, 0x9004: 5, 0x9100: 5, 0x9200: 6},
        {0xA000, 0xA006, 0xA00C, 0xA100}, {0x8000: 2}, {(0x8003, 0x8005): 2},
    )
    save_pointers(tmp_path / "p.txt", pointers)
    text = (tmp_path / "p.txt").read_text()
    assert "word 009000 05 3 2\n" in text and "long 00A000 3 6\n" in text
    assert load_pointers(tmp_path / "p.txt") == pointers


def traced(pointers, **hints):
    return trace(ROM, [Entry(0x8000, False, False)], Hints(logged_pointers=pointers, **hints))


def test_trace_takes_logged_pointers():
    cm = traced(LoggedPointers({0x9000: 5}, {0x9002}, {0x8000: 2}))
    assert cm.pointer_words == {0x9000: 5, 0x9002: None}
    assert cm.data_pointer_sites == {0x8000: 0x02A000}
    assert (cm.unused_hints, cm.stops) == ([], [])


def test_trace_takes_logged_halves():
    rom = make_rom({0x8000: b"\xA9\x10\xA9\xA0\x60"}, size=0x30000)
    pointers = LoggedPointers(halves={(0x8000, 0x8002): 2})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(logged_pointers=pointers))
    assert cm.data_pointer_half_sites == {0x8000: (0x02A010, "lo"), 0x8002: (0x02A010, "hi")}


def test_a_written_table_wins_over_logged_words():
    cm = traced(LoggedPointers({0x9000: 5, 0x9002: 5}), data_tables=[DataTable(0x9000, 1, 5)])
    assert cm.pointer_words == {0x9002: 5}


def test_a_load_used_with_several_banks_is_no_pointer():
    result = found(used((0x8001,), (0x8002,), 0x01A000), used((0x8001,), (0x8002,), 0x02A000), used((0x8001,), (0x8002,), 0x02A100))
    assert (result.loads, result.left_out) == ({}, 3)
