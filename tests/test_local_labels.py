import pytest

from tests.helpers import assemble, make_rom
from tools.emit import emit
from tools.local_labels import plan_local_labels
from tools.symbols import Symbols
from tools.trace import Entry, Hints, trace

FIRST = 0x008000


def rendered(tmp_path, code, routines, rom_names):
    rom = make_rom({FIRST: code})
    cm = trace(rom, [Entry(addr, True, True) for addr in sorted(routines or {FIRST})], Hints())
    emit(rom, cm, Symbols(rom=rom_names), tmp_path, routines=routines)
    assert assemble(tmp_path / "main.asm") == rom
    return (tmp_path / "bank_00.asm").read_text().splitlines()


def test_a_backward_target_is_a_loop_and_a_forward_target_is_a_skip():
    plan = plan_local_labels({0x8000, 0x8002, 0x8010}, {0x8000}, {0x8000: "main"}, {0x8002: [0x8008], 0x8010: [0x8004]})
    assert plan.full == {0x8002: "main_loop_1", 0x8010: "main_skip_1"}
    assert plan.short == {0x8002: ".loop_1", 0x8010: ".skip_1"}
    assert plan.owner == {0x8002: 0x8000, 0x8010: 0x8000}


def test_labels_are_numbered_in_order_within_each_routine():
    names = {0x8000: "one", 0x8100: "two"}
    refs = {0x8010: [0x8001], 0x8020: [0x8002], 0x8110: [0x8101]}
    plan = plan_local_labels({0x8000, 0x8010, 0x8020, 0x8100, 0x8110}, {0x8000, 0x8100}, names, refs)
    assert plan.full == {0x8010: "one_skip_1", 0x8020: "one_skip_2", 0x8110: "two_skip_1"}


def test_a_named_label_is_never_local_and_starts_a_scope():
    plan = plan_local_labels({0x8000, 0x8010, 0x8020}, {0x8000}, {0x8000: "one", 0x8010: "middle"}, {0x8020: [0x8001]}, {0x8010})
    assert plan.full == {0x8020: "middle_skip_1"}


def test_a_label_before_the_first_routine_of_its_bank_stays_global():
    plan = plan_local_labels({0x8000, 0x018004, 0x018010}, {0x8000, 0x018010}, {0x8000: "a", 0x018010: "b"}, {})
    assert plan.full == {}


def test_a_full_name_that_is_already_taken_is_refused():
    with pytest.raises(ValueError, match="one_skip_1"):
        plan_local_labels({0x8000, 0x8010, 0x8020}, {0x8000, 0x8020}, {0x8000: "one", 0x8020: "one_skip_1"}, {0x8010: [0x8001]})


def test_branches_inside_a_routine_use_the_short_name(tmp_path):
    code = bytes([0xCA, 0xD0, 0xFD, 0x60])
    lines = rendered(tmp_path, code, {FIRST}, {FIRST: "start"})
    assert ".loop_1:" not in lines
    assert "bne start" in lines
    assert ".loop_1:" in rendered(tmp_path, bytes([0xEA]) + code, {FIRST}, {FIRST: "start"})


def test_a_branch_from_another_routine_uses_the_full_name(tmp_path):
    code = bytes([0x20, 0x09, 0x80, 0xF0, 0x01, 0xEA, 0x60, 0xEA, 0xEA, 0xEA, 0x80, 0xFA])
    lines = rendered(tmp_path, code, {FIRST, FIRST + 9}, {FIRST: "start", FIRST + 9: "other"})
    assert "beq .loop_1" in lines
    assert "bra start_loop_1" in lines


def test_a_data_label_does_not_end_the_scope_when_a_local_label_follows(tmp_path):
    code = bytes([0xAF, 0x08, 0x80, 0x00, 0xF0, 0x03, 0x80, 0x01, 0x12, 0x60])
    lines = rendered(tmp_path, code, {FIRST}, {FIRST: "start", FIRST + 8: "number"})
    assert "#number:" in lines
    assert lines.index("#number:") < lines.index(".skip_1:")


def test_without_routines_labels_stay_as_they_were(tmp_path):
    code = bytes([0xEA, 0xCA, 0xD0, 0xFD, 0x60])
    assert "code_008001:" in rendered(tmp_path, code, None, {FIRST: "start"})
