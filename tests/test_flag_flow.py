import pytest

from tests.helpers import make_rom
from tools.hints import Hints, JumpTable, load_hints
from tools.trace import Entry, trace

SEP30 = b"\xE2\x30"
REP30 = b"\xC2\x30"


def run(chunks, hints=None, entry=(0x8000, True, True)):
    return trace(make_rom(chunks), [Entry(*entry)], hints or Hints())


def test_flags_after_a_call_are_those_the_routine_leaves():
    cm = run({0x8000: b"\x20\x00\x90\xA9\x34\x12\x60", 0x9000: REP30 + b"\x60"})
    assert cm.instrs[0x8003].size == 3


def test_routine_that_saves_flags_gives_each_caller_its_own_back():
    chunks = {
        0x8000: b"\x20\x00\x90\xA9\x12" + REP30 + b"\x20\x00\x90\xA9\x34\x12\x60",
        0x9000: b"\x08" + REP30 + b"\x28\x60",
    }
    cm = run(chunks)
    assert cm.instrs[0x8003].size == 2
    assert cm.instrs[0x800A].size == 3
    assert cm.conflicts == []


def test_flags_come_back_through_nested_calls_and_tail_jumps():
    chunks = {
        0x8000: b"\x20\x00\x90\xA9\x34\x12\x60",
        0x9000: b"\x20\x00\xA0" + b"\x4C\x00\xB0",
        0xA000: REP30 + b"\x60",
        0xB000: b"\xA9\x34\x12\x60",
    }
    cm = run(chunks)
    assert cm.instrs[0xB000].size == 3
    assert cm.instrs[0x8003].size == 3


def test_recursion_still_finishes():
    chunks = {0x8000: b"\x20\x00\x90\xA9\x12\x60", 0x9000: b"\xF0\x03\x20\x00\x90\x60"}
    cm = run(chunks)
    assert cm.instrs[0x8003].size == 2


def test_indirect_call_uses_what_its_routines_leave():
    chunks = {0x8000: b"\xFC\x00\x90\xA9\x34\x12\x60", 0x9000: b"\x04\x90\x07\x90" + REP30 + b"\x60" + REP30 + b"\x60"}
    cm = run(chunks, Hints(jump_tables=[JumpTable(0x8000, 0x9000, 2, 0)]))
    assert cm.instrs[0x8003].size == 3


def test_call_that_can_leave_two_states_is_a_conflict():
    chunks = {0x8000: b"\x20\x00\x90\xA9\x34\x12\x60", 0x9000: b"\xF0\x03" + REP30 + b"\x60" + SEP30 + b"\x60"}
    cm = run(chunks)
    assert [c.addr for c in cm.conflicts] == [0x8003]


def test_returns_hint_wins_over_what_the_routine_leaves():
    chunks = {0x8000: b"\x20\x00\x90\xA9\x34\x12\x60", 0x9000: SEP30 + b"\x60"}
    cm = run(chunks, Hints(returns={0x9000: (False, False)}))
    assert cm.instrs[0x8003].size == 3


def test_returns_hint_can_say_the_flags_are_kept(tmp_path):
    path = tmp_path / "hints.yaml"
    path.write_text("returns:\n  $00:9000: keep\n")
    hints = load_hints(str(path))
    chunks = {0x8000: REP30 + b"\x20\x00\x90\xA9\x34\x12\x60", 0x9000: SEP30 + b"\x60"}
    cm = run(chunks, hints)
    assert cm.instrs[0x8005].size == 3
    assert cm.unused_hints == []


def test_mixed_flags_that_decode_the_same_are_not_a_conflict():
    chunks = {0x8000: b"\x20\x00\x90" + REP30 + b"\x20\x00\x90\x60", 0x9000: b"\xAD\x00\x10\x60"}
    cm = run(chunks)
    assert cm.conflicts == []
    assert [c.addr for c in cm.mixed_flags] == [0x9000]


def test_mixed_flags_that_change_an_immediate_are_a_conflict():
    chunks = {0x8000: b"\x20\x00\x90" + REP30 + b"\x20\x00\x90\x60", 0x9000: b"\xAD\x00\x10\xA9\x12\x60"}
    assert [c.addr for c in run(chunks).conflicts] == [0x9000]


def test_mixed_flags_are_followed_into_calls():
    chunks = {
        0x8000: b"\x20\x00\x90" + REP30 + b"\x20\x00\x90\x60",
        0x9000: b"\x20\x00\xA0\x60",
        0xA000: b"\xA9\x12\x60",
    }
    assert [c.addr for c in run(chunks).conflicts] == [0x9000]


def test_mixed_flags_set_before_use_are_fine():
    chunks = {0x8000: b"\x20\x00\x90" + REP30 + b"\x20\x00\x90\x60", 0x9000: SEP30 + b"\xA9\x12\x60"}
    assert run(chunks).conflicts == []


def test_plp_after_a_stack_switch_needs_a_hint(tmp_path):
    chunks = {0x8000: b"\x1B\x28\xA9\x34\x12\x60"}
    assert [s.reason for s in run(chunks).stops] == ["plp_unknown"]
    path = tmp_path / "hints.yaml"
    path.write_text("plp_flags:\n  $00:8001: [false, false]\n")
    cm = run(chunks, load_hints(str(path)))
    assert cm.stops == [] and cm.unused_hints == []
    assert cm.instrs[0x8002].size == 3


def test_jump_through_ram_needs_a_hint(tmp_path):
    chunks = {0x8000: b"\x7C\x32\x00"}
    assert [s.reason for s in run(chunks).stops] == ["indirect"]
    path = tmp_path / "hints.yaml"
    path.write_text("ram_jumps:\n- $00:8000\n")
    cm = run(chunks, load_hints(str(path)))
    assert cm.stops == [] and cm.unused_hints == []


def test_ram_jump_hint_on_a_rom_table_is_unused(tmp_path):
    cm = run({0x8000: b"\x60"}, Hints(ram_jumps=[0x8000]))
    assert cm.unused_hints == [("ram_jump", "$00:8000")]


def test_loop_that_keeps_saving_flags_finishes():
    chunks = {0x8000: b"\x20\x00\x90" + REP30 + b"\x20\x00\x90\x60", 0x9000: b"\x08\xF0\xFD\x60"}
    assert run(chunks).conflicts == []


MIXED = {0x8000: b"\x20\x00\x90" + REP30 + b"\x20\x00\x90\x60", 0x9000: b"\xAD\x00\x10\xA9\x12\x60"}


def test_pinned_flags_settle_a_conflict(tmp_path):
    path = tmp_path / "hints.yaml"
    path.write_text("flags:\n  $00:9003: [true, true]\n")
    cm = run(MIXED, load_hints(str(path)))
    assert cm.conflicts == [] and cm.unused_hints == []
    assert cm.instrs[0x9003].size == 2


def test_pinned_flags_carry_on_to_the_caller():
    chunks = {0x8000: REP30 + b"\x20\x00\x90\xA9\x12\x60", 0x9000: b"\xEA\x60"}
    cm = run(chunks, Hints(flags={0x9000: (True, True)}))
    assert cm.instrs[0x8005].size == 2


def test_pin_that_changes_nothing_is_unused():
    cm = run({0x8000: b"\xEA\x60"}, Hints(flags={0x8001: (True, True)}))
    assert cm.unused_hints == [("flags", "$00:8001")]
