from types import SimpleNamespace

import pytest

from tests.helpers import make_rom
from tools.decode import decode
from tools.emit_data import data_label_names, data_target, indirect_target, plan_data_pointers, split_mirror
from tools.symbols import Symbols

ROM = make_rom({0x8000: b"\x60", 0x018000: b"\x60"})


def _instr(code, addr=0x8000):
    return decode(code + bytes(4), 0, addr, True, True)


@pytest.mark.parametrize("operand,expected", [
    (0x018000, (0x018000, 0)),
    (0x818000, (0x018000, 0x800000)),
    (0x418000, (0x018000, 0x400000)),
    (0xC18000, (0x018000, 0xC00000)),
])
def test_split_mirror_keeps_the_mirror_bits(operand, expected):
    assert split_mirror(operand) == expected


def test_absolute_read_uses_the_data_bank():
    read = _instr(b"\xAD\x00\x90")
    assert data_target(ROM, read, 0x81) == (0x019000, 0)
    assert data_target(ROM, read, 0x7E) is None
    assert data_target(ROM, read, None) == "raw"
    assert data_target(ROM, read, 0x02) == "raw"


def test_long_read_needs_no_data_bank():
    assert data_target(ROM, _instr(b"\xAF\x00\x90\x81"), None) == (0x019000, 0x800000)
    assert data_target(ROM, _instr(b"\xAF\x00\x90\x7E"), None) is None


def test_jumps_and_ram_operands_are_not_data():
    assert data_target(ROM, _instr(b"\x4C\x00\x90"), 0) is None
    assert data_target(ROM, _instr(b"\xF4\x00\x90"), 0) is None
    assert data_target(ROM, _instr(b"\xAD\x00\x10"), 0) is None


def test_indirect_jump_needs_a_known_table():
    jump = _instr(b"\x7C\x00\x90")
    assert indirect_target(ROM, jump, {0x9000}) == (0x9000, 0)
    assert indirect_target(ROM, jump, set()) == "raw"
    assert indirect_target(ROM, _instr(b"\x7C\x00\x10"), set()) is None


def test_label_names_come_from_symbols_then_the_address():
    names = data_label_names(Symbols({0x8010: "speed_table"}), {0x8010, 0x8020, 0x8030}, {0x8030})
    assert names == {0x8010: "speed_table", 0x8020: "data_008020", 0x8030: "jtbl_008030"}


def _pointer_case(target):
    cm = SimpleNamespace(data_pointer_sites={0x8000: target}, data_pointer_pair_sites={}, data_pointer_half_sites={})
    placed = SimpleNamespace(starts={0x8000}, covered={0x8000: 0x8000, 0x8001: 0x8000})
    return cm, placed, SimpleNamespace(items={0x9000: (None, 2, 0, 0)})


def test_pointer_into_a_table_entry_is_anchored_to_the_entry():
    cm, placed, tables = _pointer_case(0x9001)
    assert plan_data_pointers(ROM, cm, placed, tables, (), set()) == ({0x8000: (0x9000, 1, "lo")}, {0x9000})


@pytest.mark.parametrize("target,message", [(0x8001, "inside an instruction"), (0x058000, "not in the ROM")])
def test_bad_pointer_targets_are_refused(target, message):
    cm, placed, tables = _pointer_case(target)
    with pytest.raises(ValueError, match=message):
        plan_data_pointers(ROM, cm, placed, tables, (), set())
