import pytest

from tests.helpers import make_rom
from tools.hints import Hints, PointerTable, load_hints
from tools.logged_pointers import LoggedPointers
from tools.pointer_tables import walk_tables
from tools.trace import Entry, trace


def walked(data, at=0x068000, **hint):
    return walk_tables(make_rom({at: data}, size=0x180000), [PointerTable([at], **hint)])


def walk(data, at=0x068000, **hint):
    return walked(data, at, **hint).sites


def test_words_end_at_their_lowest_target():
    assert walk(b"\x06\x80\x05\x80\x05\x80\x07\x80", form="words") == {0x068000: 6, 0x068002: 6}


def test_words_with_a_count_and_another_bank():
    assert walk(b"\x06\x90\x05\x90\x05\x90", form="words", bank=5, count=2) == {0x068000: 5, 0x068002: 5}


def test_words_that_point_backwards_need_a_count():
    with pytest.raises(ValueError, match=r"\$06:8000"):
        walk(b"\x00\x80\x00\x00", form="words")


def test_longs_that_lead_to_longs():
    data = b"\x06\x80\x06\x0C\x80\x06" + b"\x0F\x80\x06\x00\x90\x07" + b"\x0F\x80\x06" + b"\xFF"
    assert walk(data, form="longs", to="longs") == dict.fromkeys((0x068000, 0x068003, 0x068006, 0x068009, 0x06800C))


def test_words_that_lead_to_words():
    data = b"\x04\x80\x06\x80" + b"\x0A\x80" + b"\x08\x80" + b"\xFF" * 4
    assert walk(data, form="words", to="words") == {0x068000: 6, 0x068002: 6, 0x068004: 6, 0x068006: 6}


def test_tile_sets():
    data = b"\x04\x00\x11\x00" + b"\x0C\xA0\xBE\x2B\x40\x4F" + b"\x0C\x60\xBF\x2B\x40\xCF" + b"\xEE\x00"
    assert walk(data, form="tile_sets") == {0x068005: None, 0x06800B: None}


def test_tile_loads_skip_ram():
    data = b"\x40\x01\x00\x60\x00\x80\x2F" + b"\x00\x2E\x00\x11\x00\x00\x7F" + b"\xFF\xFF"
    assert walk(data, form="tile_loads") == {0x068004: None}


def test_palette_script_with_a_loop():
    data = b"\x6E\x02" + b"\x07\xC0\xE3" + b"\x07\xC4\xE3" + b"\x00\xF9\xFF"
    assert walk(data, form="palette_script") == {0x068003: 0x0C, 0x068006: 0x0C}


def test_palette_script_that_jumps_ahead():
    data = b"\x6E\x02" + b"\x07\xC0\xE3" + b"\x00\x04\x00" + b"\xEE\xEE" + b"\x07\xC4\xE3" + b"\x00\xF4\xFF"
    assert walk(data, form="palette_script") == {0x068003: 0x0C, 0x06800B: 0x0C}


def test_palette_list():
    data = b"\x10\x00\xB1\x80" + b"\x08\x20\xB1\x40" + b"\x00"
    assert walk(data, form="palette_list") == {0x068001: 0x0C, 0x068005: 0x0C}


def test_level_palettes():
    data = b"\x04\x00\x06\x00" + b"\x08\x00\x0A\x00" + b"\xFF\xFF" + b"\x80\xD3\x60" + b"\xFF\xFF"
    assert walk(data, form="level_palettes") == {0x06800A: 0x0C}


def test_hint_file(tmp_path):
    path = tmp_path / "hints.yaml"
    path.write_text(
        "pointer_tables:\n"
        "- {at: $05:8000, form: words, to: palette_script}\n"
        "- {at: [$05:9609, $05:9BFC], form: tile_sets}\n"
        "- {at: $06:BB35, form: words, bank: 5, count: 8}\n"
    )
    assert load_hints(str(path)).pointer_tables == [
        PointerTable([0x058000], "words", to="palette_script"),
        PointerTable([0x059609, 0x059BFC], "tile_sets"),
        PointerTable([0x06BB35], "words", bank=5, count=8),
    ]


@pytest.mark.parametrize("line", [
    "{at: $05:8000, form: sprites}",
    "{at: $05:8000, form: words, to: sprites}",
    "{at: $05:8000, form: tile_sets, to: words}",
    "{at: $05:8000}",
])
def test_bad_hints(tmp_path, line):
    path = tmp_path / "hints.yaml"
    path.write_text(f"pointer_tables:\n- {line}\n")
    with pytest.raises(ValueError, match="pointer_tables"):
        load_hints(str(path))


def test_trace_uses_them_before_logged_words():
    rom = make_rom({0x8000: b"\x60", 0x068000: b"\x04\x80\x05\x80\x00\x00"}, size=0x180000)
    hints = Hints(pointer_tables=[PointerTable([0x068000], "words")], logged_pointers=LoggedPointers({0x068001: 6}))
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    assert cm.pointer_words == {0x068000: 6, 0x068002: 6}


def test_tile_sets_skip_ram():
    data = b"\x02\x00" + b"\x20\x00\x00\x7F\x00\x64" + b"\x20\x00\x90\x07\x00\xE5"
    assert walk(data, form="tile_sets") == {0x068009: None}


def test_the_last_table_ends_at_the_data_of_the_others():
    data = b"\x04\x80\x06\x80" + b"\x0A\x80" + b"\x0D\x80\x0D\x80" + b"\x55\x55\x55\x55"
    assert walk(data, form="words", to="words") == dict.fromkeys(range(0x068000, 0x06800A, 2), 6)


def test_wireframes_hold_high_byte_first_pointers():
    data = b"\x04\x80\x02\x00" + b"\x80\x0E\x80\x14\x01" + b"\xFF\xFF\x80\x0E\x02"
    found = walked(data, form="wireframes", count=1)
    first, second = 0x06800E, 0x068014
    assert found.sites == {0x068000: 6}
    assert found.split == {
        0x068004: (first, 8), 0x068005: (first, 0), 0x068006: (second, 8), 0x068007: (second, 0),
        0x06800B: (first, 8), 0x06800C: (first, 0),
    }


def test_trace_keeps_split_pointers():
    rom = make_rom({0x8000: b"\x60", 0x068000: b"\x04\x80\x01\x00" + b"\xFF\xFF\x80\x09\x01"}, size=0x180000)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(pointer_tables=[PointerTable([0x068000], "wireframes", count=1)]))
    assert cm.pointer_bytes == {0x068006: (0x068009, 8), 0x068007: (0x068009, 0)}


def test_sound_streams_are_distances_from_the_bank_start():
    data = b"\x09\x00\x00" + b"\x00\x00\x00" + b"\x04\x01\x01"
    found = walked(data, form="sound_streams")
    assert found.distances == {0x068000: 0x068009, 0x068006: 0x078104}
    assert found.sites == {}


def test_level_palettes_skip_a_missing_list():
    data = b"\x04\x00\x08\x00" + b"\x0A\x00\xFF\xFF" + b"\x0A\x00" + b"\x80\xD3\x60" + b"\xFF\xFF"
    assert walk(data, form="level_palettes") == {0x06800A: 0x0C}


def test_level_tiles():
    ram = b"\x00\x02\x00\x40\x00\x00\x7F\x0C\x00"
    tiles = b"\x00\x10\x00\x08\x80\xE5\x3E\x0C\x00"
    data = b"\x04\x00\x06\x00" + b"\x08\x00\x0A\x00" + b"\x00\x00" + ram + tiles + b"\x00\x00"
    assert walk(data, form="level_tiles") == {0x068017: None}


def test_tile_set_offsets_wrap_back_in_the_bank():
    record = b"\x10\x00\x80\x01\x00\xE0"
    rom = make_rom({0x068100: record, 0x068200: b"\x04\x00\x00\xFF" + record}, size=0x180000)
    assert walk_tables(rom, [PointerTable([0x068200], "tile_sets")]).sites == {0x068101: None, 0x068205: None}


def test_a_zero_tile_set_offset_is_empty():
    data = b"\x00\x00\x04\x00" + b"\x10\x00\x80\x01\x00\xE0"
    assert walk(data, form="tile_sets") == {0x068005: None}
