from tools.match_x2 import FEWEST_FIXED, Match, counterpart, find, grade, masked, routine_at, routines
from tools.trace import CodeMap
from tools.decode import decode


def code_map(rom, start, count, m8=True, x8=True):
    cm = CodeMap.empty()
    addr = start
    for _ in range(count):
        instr = decode(rom, addr & 0x7FFF, addr, m8, x8)
        cm.instrs[addr] = instr
        addr += instr.size
    return cm


CODE = bytes.fromhex("A512 F003 8D1234 C907 D002 A900 20F0F0 E610 60")
MOVED = bytes.fromhex("A512 F003 8D7856 C907 D002 A900 20ABCD E610 60")


def rom_with(*parts):
    rom = bytearray(0x8000)
    for at, data in parts:
        rom[at : at + len(data)] = data
    return bytes(rom)


def test_addresses_are_hidden_and_the_rest_is_kept():
    cm = code_map(CODE + bytes(8), 0x8000, 3)
    assert [masked(CODE, a - 0x8000, cm.instrs[a]) for a in sorted(cm.instrs)] == [
        (0xA5, 0x12), (0xF0, 0x03), (0x8D, None, None),
    ]


def test_find_lists_every_place_that_fits():
    rom = rom_with((0x100, MOVED), (0x900, MOVED))
    pattern = (0xA5, 0x12, 0xF0, 0x03, 0x8D, None, None, 0xC9, 0x07)
    assert find(rom, pattern) == [0x100, 0x900]


def test_a_pattern_can_start_with_hidden_bytes():
    assert find(rom_with((0x10, b"\x01\x02\x03\x04")), (None, 0x02, 0x03)) == [0x10]


def test_a_routine_runs_to_its_end():
    cm = code_map(CODE + bytes(8), 0x8000, 9)
    assert len(routine_at(cm, CODE, 0x8000, {0x8000})) == len(CODE)


def test_a_routine_stops_at_the_next_one():
    cm = code_map(CODE + bytes(8), 0x8000, 9)
    assert len(routine_at(cm, CODE, 0x8000, {0x8000, 0x8007})) == 7


def test_only_one_long_match_is_sure():
    long = tuple(range(FEWEST_FIXED))
    assert grade(0x8000, long, [0x20]) == Match(0x8000, "sure", (0x8020,))
    assert grade(0x8000, long, [0x20, 0x8040]) == Match(0x8000, "possible", (0x8020, 0x018040))
    assert grade(0x8000, (1, None, None), [0x20]).kind == "possible"
    assert grade(0x8000, long, []) == Match(0x8000, "failed", ())


def test_the_place_inside_a_routine_can_be_found():
    cm = code_map(CODE + bytes(8), 0x8000, 9)
    rom = rom_with((0x345, MOVED))
    assert counterpart(cm, CODE, rom, 0x8007) == [0x834C]
    assert counterpart(cm, CODE, rom_with((0x345, MOVED), (0x700, MOVED)), 0x8007) == [0x834C, 0x8707]


def test_routines_are_seeds_and_called_places():
    cm = code_map(bytes.fromhex("EA 200680 EA 60 EA 60"), 0x8000, 6)
    cm.seeds = {0x8000}
    assert routines(cm) == {0x8000, 0x8006}
