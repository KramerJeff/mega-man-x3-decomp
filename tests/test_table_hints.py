import pytest

from tests.helpers import make_rom
from tools.facts import Facts
from tools.hints import JumpTable, load_hints
from tools.table_hints import find_tables, write_tables

CALL = b"\xFC\x00\x90\x60"


def facts(jumps, ops=()):
    found = Facts()
    found.jumps.update(jumps)
    for addr in ops:
        found.ops[addr] = None
    return found


def test_table_runs_up_to_its_first_routine():
    rom = make_rom({0x8000: CALL, 0x9000: b"\x04\x90\x05\x90\x60\x60"})
    found = find_tables(rom, facts([(0x8000, 0x9005)]))
    assert found == [JumpTable(0x8000, 0x9000, 2, 0x00)]


def test_table_stops_at_logged_code_when_its_routines_come_earlier():
    rom = make_rom({0x8000: CALL, 0x8010: b"\x60", 0x9000: b"\x10\x80\x10\x80\xA9\xA9"})
    found = find_tables(rom, facts([(0x8000, 0x8010)], [0x9004]))
    assert [t.count for t in found] == [2]


def test_table_stops_at_the_next_table():
    rom = make_rom({0x8000: CALL + b"\xFC\x02\x90\x60", 0x8010: b"\x60", 0x9000: b"\x10\x80\x10\x80\x00\x00"})
    found = find_tables(rom, facts([(0x8000, 0x8010), (0x8004, 0x8010)]))
    assert [(t.table, t.count) for t in found] == [(0x9000, 1), (0x9002, 1)]


def test_table_right_after_the_jump_needs_no_hint():
    rom = make_rom({0x8000: b"\x7C\x03\x80\x05\x80\x60"})
    assert find_tables(rom, facts([(0x8000, 0x8005)])) == []


def test_jump_through_ram_is_not_a_table():
    rom = make_rom({0x8000: b"\x7C\x32\x00"})
    assert find_tables(rom, facts([(0x8000, 0x9000)])) == []


def test_logged_target_missing_from_the_table_is_an_error():
    rom = make_rom({0x8000: CALL, 0x9000: b"\x02\x90\x60"})
    with pytest.raises(ValueError, match=r"\$00:8000"):
        find_tables(rom, facts([(0x8000, 0x9100)]))


def test_tables_round_trip_through_a_hint_file(tmp_path):
    path = tmp_path / "hints.yaml"
    tables = [JumpTable(0x8000, 0x9000, 2, 0x00)]
    write_tables(path, tables)
    assert load_hints(str(path)).jump_tables == tables


def test_interrupt_logged_right_after_a_jump_is_ignored():
    rom = make_rom({0x8000: CALL, 0x9000: b"\x02\x90\x60"})
    found = find_tables(rom, facts([(0x8000, 0x9002), (0x8000, 0x7E1FEF)]))
    assert [t.count for t in found] == [1]


def test_table_in_an_odd_bank():
    rom = make_rom({0x18000: CALL, 0x19000: b"\x02\x90\x60"})
    assert [t.count for t in find_tables(rom, facts([(0x18000, 0x19002)]))] == [1]


def test_table_that_reaches_into_the_next_one_keeps_its_logged_targets():
    rom = make_rom({0x8000: CALL + b"\xFC\x02\x90\x60", 0x9000: b"\x04\x90\x05\x90\x60\x60"})
    found = find_tables(rom, facts([(0x8000, 0x9005), (0x8004, 0x9005)]))
    assert [(t.table, t.count) for t in found] == [(0x9000, 2), (0x9002, 1)]


def test_table_with_an_empty_entry_keeps_the_entries_after_it():
    rom = make_rom({0x8000: CALL, 0x9000: b"\x06\x90\x00\x00\x07\x90\x60\x60"})
    assert [t.count for t in find_tables(rom, facts([(0x8000, 0x9007)]))] == [3]
