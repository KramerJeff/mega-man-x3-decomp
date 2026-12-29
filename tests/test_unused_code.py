from tests.helpers import make_rom
from tools.hints import Entry, Hints, RamCode
from tools.trace import trace
from tools.unused_code import find_unused


def unused(chunks):
    rom = make_rom(chunks)
    return find_unused(rom, trace(rom, [Entry(0x8000, True, True)], Hints()))


def test_finds_a_routine_left_between_traced_routines():
    code = b"\x20\x09\x80\x60" + b"\xA9\x01\x85\x10\x60" + b"\x60"
    assert unused({0x8000: code}) == [Entry(0x8004, True, True)]


def test_finds_each_routine_in_a_gap():
    code = b"\x20\x0E\x80\x60" + b"\xA9\x01\x85\x10\x60" + b"\xA9\x02\x85\x10\x60" + b"\x60"
    assert unused({0x8000: code}) == [Entry(0x8004, True, True), Entry(0x8009, True, True)]


def test_follows_a_branch_over_a_return():
    code = b"\x20\x0A\x80\x60" + b"\xD0\x01\x60\xE6\x10\x60" + b"\x60"
    assert unused({0x8000: code}) == [Entry(0x8004, True, True)]


def test_picks_the_flags_that_fill_the_gap():
    code = b"\x20\x0A\x80\x60" + b"\xA9\x00\x10\x85\x20\x60" + b"\x60"
    assert unused({0x8000: code}) == [Entry(0x8004, False, True)]


def test_ignores_bytes_that_call_into_the_middle_of_an_instruction():
    code = b"\x20\x0B\x80\x60" + b"\xE6\x10\x20\x01\x80\xEA\x60" + b"\x60"
    assert unused({0x8000: code}) == []


def test_ignores_data_that_runs_into_a_break():
    code = b"\x20\x09\x80\x60" + b"\x01\x02\x00\x03\x04" + b"\x60"
    assert unused({0x8000: code}) == []


def test_ignores_empty_space_after_the_code():
    assert unused({0x8000: b"\x60"}) == []


def test_ignores_a_gap_that_is_only_partly_code():
    code = b"\x20\x0B\x80\x60" + b"\xA9\x01\x85\x10\x60" + b"\x00\x00" + b"\x60"
    assert unused({0x8000: code}) == []


def test_ignores_bytes_that_run_into_the_next_bank():
    code = b"\x22\x00\x80\x01\x60"
    assert unused({0x8000: code + b"\xEA" * (0x8000 - len(code)), 0x18000: b"\x60"}) == []


def test_empty_space_at_the_end_of_a_bank_is_not_part_of_the_gap():
    code = b"\x60" + b"\xA9\x01\x85\x10\x60"
    assert unused({0x8000: code + b"\xFF" * (0x8000 - len(code))}) == [Entry(0x8001, True, True)]


def test_a_call_into_ram_code_is_checked_against_its_rom_copy():
    code = b"\x22\x00\x20\x7E\x20\x0D\x80\x60" + b"\x22\x00\x20\x7E\x60" + b"\x60"
    rom = make_rom({0x8000: code, 0x9000: b"\x6B"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(ram_code=[RamCode(0x9000, 0x7E2000, 1)]))
    assert find_unused(rom, cm) == [Entry(0x8008, True, True)]


def test_ignores_empty_space_before_the_code():
    code = b"\x22\x40\x80\x01\x60"
    assert unused({0x8000: code, 0x18000: b"\xFF" * 0x40 + b"\x60"}) == []


def test_ignores_bytes_that_call_ram():
    code = b"\x20\x09\x80\x60" + b"\x22\x00\xDE\x7F\x60" + b"\x60"
    assert unused({0x8000: code}) == []
