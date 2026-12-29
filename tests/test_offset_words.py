import pytest

from tests.helpers import make_rom
from tools import offset_words
from tools.offset_words import walk


def _flagged_records(walker):
    def last_byte(at):
        while not walker.byte(at + 1) & 0x80:
            at += 3
        walker.add_word(at + 3, at + 3)
        return at + 4

    walker.add_records(walker.offsets(walker.base), last_byte)


@pytest.fixture
def demo_form(monkeypatch):
    monkeypatch.setitem(offset_words.FORMS, "demo", _flagged_records)


RECORDS = bytes([1, 0x85, 3, 0xFD, 0xFF]) + bytes([2, 0x05, 3, 2, 0x85, 4, 0xFA, 0xFF])


def test_walk_finds_offsets_loop_words_and_records(demo_form):
    found = walk(make_rom({0x019000: bytes([4, 0, 9, 0]) + RECORDS}), 0x019000, "demo")
    assert found.words == {0x019000: (0x019004, 0x019000), 0x019002: (0x019009, 0x019000),
                           0x019007: (0x019004, 0x019007), 0x01900F: (0x019009, 0x01900F)}
    assert found.end == 0x019010
    assert found.safe == {0x019004, 0x019009}


def test_a_negative_offset_does_not_end_the_word_list(demo_form):
    before = bytes([1, 0x85, 3, 0, 0])
    rom = make_rom({0x018FF0: before, 0x019000: bytes([0xF0, 0xFF, 4, 0]) + RECORDS[:5]})
    found = walk(rom, 0x019000, "demo")
    assert found.words[0x019000] == (0x018FF0, 0x019000)
    assert found.words[0x019002] == (0x019004, 0x019000)
    assert found.end == 0x019008


def test_a_fixed_count_reads_that_many_offsets(monkeypatch):
    monkeypatch.setitem(offset_words.FORMS, "fixed", lambda w: w.add_records(w.offsets(w.base, 2), lambda at: at + 3))
    found = walk(make_rom({0x019000: bytes([4, 0, 8, 0, 9, 9, 9, 9])}), 0x019000, "fixed")
    assert sorted(found.words) == [0x019000, 0x019002]
    assert found.end == 0x01900B


def test_a_record_inside_another_is_not_a_safe_insert_point(monkeypatch):
    monkeypatch.setitem(offset_words.FORMS, "nested", lambda w: w.add_records(w.offsets(w.base, 2), lambda at: at + 5))
    found = walk(make_rom({0x019000: bytes([4, 0, 6, 0])}), 0x019000, "nested")
    assert found.safe == {0x019004}


def test_unknown_form_is_an_error():
    with pytest.raises(ValueError, match="form"):
        walk(make_rom({0x019000: b"\x00"}), 0x019000, "nope")
