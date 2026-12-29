import pytest

from tests.helpers import make_rom
from tools.cx4_trace import trace_cx4
from tools.hints import Cx4Program

STOP = 0xFC00


def run(pages, entries=(0,)):
    words = [0xFFFF] * (0x100 * (max(pages) + 1))
    for page, code in pages.items():
        for i, word in enumerate(code):
            words[page * 0x100 + i] = word
    rom = make_rom({0x18000: b"".join(w.to_bytes(2, "little") for w in words)})
    return trace_cx4(rom, Cx4Program(0x18000, len(words), [0x18000 + 2 * e for e in entries]))


def test_follows_jumps_calls_and_skips():
    program = run({0: [0x2804, 0x2501, 0x0806, STOP, 0x3C00, 0x0000, STOP]})
    assert program.reached == {0, 1, 2, 3, 4, 6}
    assert program.targets == {0: 4, 2: 6}
    assert program.labels == {0, 4, 6}
    assert program.stops == []


def test_far_jump_uses_the_page_register():
    program = run({0: [0x7C02, 0x0A03], 2: [0, 0, 0, STOP]})
    assert program.targets == {1: 0x203}
    assert program.page_sites == {0: 0x203}
    assert program.reached == {0, 1, 0x203}


def test_running_off_a_page_goes_to_the_page_register():
    program = run({0: [0x7C01] + [0] * 0xFF, 1: [STOP]})
    assert 0x100 in program.reached
    assert 0x100 in program.labels


def test_far_jump_without_a_known_page_is_a_stop():
    assert run({0: [0x0A03, STOP]}).stops == [0]


def test_page_register_survives_a_call_that_leaves_it_alone():
    program = run({0: [0x7C01, 0x2804, 0x0A00, STOP, 0x3C00], 1: [STOP]})
    assert program.targets[2] == 0x100


def test_call_that_changes_the_page_register_loses_it():
    program = run({0: [0x7C01, 0x2804, 0x0A00, STOP, 0x6360, 0x3C00], 1: [STOP]})
    assert program.stops == [2]


def test_word_that_is_no_instruction_is_refused():
    with pytest.raises(ValueError, match="01:8000"):
        run({0: [0x0405]})


def test_page_register_put_back_by_the_callee_is_known():
    program = run({0: [0x7C01, 0x2804, 0x0A00, STOP, 0x7C02, 0x7C01, 0x3C00], 1: [STOP]})
    assert program.stops == []
    assert program.targets[2] == 0x100


def test_each_caller_gets_its_own_page_back():
    program = run({0: [0x7C01, 0x2807, 0x0A00], 3: [0x7C02, 0x7D00, 0x7C02, 0x0A00], 1: [0x7C00, 0x2A07, 0x7C02, 0x0A00], 2: [STOP]} | {0: [0x7C01, 0x2807, 0x0A00, 0, 0, 0, 0, 0x3C00]})
    assert program.stops == []
    assert program.targets == {1: 7, 2: 0x100, 0x101: 7, 0x103: 0x200}


def test_a_writer_of_the_page_register_through_a_store_loses_it():
    assert run({0: [0x7C01, 0xE028, 0x0A00], 1: [STOP]}).stops == [2]


def test_writing_the_program_counter_is_a_stop():
    assert run({0: [0xE020, STOP]}).stops == [0]
