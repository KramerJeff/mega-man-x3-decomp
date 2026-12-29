import pytest

from tests.helpers import assemble, make_rom
from tools.emit import emit
from tools.hints import Cx4Program, Hints
from tools.symbols import Symbols
from tools.trace import CodeMap, trace
from tools.validate_hints import validate

AT = 0x018000


def program_rom(words, size=0x200):
    padded = list(words) + [0xFFFF] * (size - len(words))
    return make_rom({0x008000: b"\x60", AT: b"".join(w.to_bytes(2, "little") for w in padded)})


def emitted(tmp_path, rom, names=None, entries=(AT,), words=0x200):
    cm = trace(rom, [], Hints(cx4_programs=[Cx4Program(AT, words, list(entries))]))
    written = emit(rom, cm, Symbols(rom=names or {}, ram={}), tmp_path)
    return cm, written, (tmp_path / "bank_01.asm").read_text().splitlines()


def test_program_becomes_macros_that_build_the_same_bytes(tmp_path):
    words = [0x7C01, 0x0A02] + [0xFFFF] * 0x100 + [0x6400, 0x0804, 0xFC00]
    rom = program_rom(words)
    _, written, lines = emitted(tmp_path, rom)
    assert assemble(written[0]) == rom
    assert lines[:10] == [
        "org $018000",
        "cx4_program:",
        "cx4_018000:",
        "%cx_page(cx_page(cx4_018204))",
        "%cx_jump_far(cx_offset(cx4_018204))",
        "fillbyte $FF",
        "fill 512",
        "cx4_018204:",
        "%cx_load_imm($00)",
        "%cx_jump(cx_offset(cx4_018208))",
    ]
    assert written.cx4_raw_words == 0


def test_named_routine_is_used_everywhere(tmp_path):
    rom = program_rom([0x2802, 0xFC00, 0x3C00])
    _, written, lines = emitted(tmp_path, rom, {AT: "cx4_start", AT + 4: "cx4_nothing"})
    assert lines[1:7] == ["cx4_program:", "cx4_start:", "%cx_call(cx_offset(cx4_nothing))", "%cx_stop()", "cx4_nothing:", "%cx_return()"]
    assert written.unplaced == 0
    assert assemble(written[0]) == rom


def test_word_nothing_reaches_stays_a_number_and_is_counted(tmp_path):
    rom = program_rom([0xFC00, 0x3C00])
    _, written, lines = emitted(tmp_path, rom)
    assert written.cx4_raw_words == 1
    assert "dw $3C00" in lines
    assert assemble(written[0]) == rom


def test_no_program_means_no_macro_file(tmp_path):
    rom = make_rom({0x008000: b"\x60"})
    emit(rom, CodeMap.empty(), Symbols(rom={}, ram={}), tmp_path)
    assert not (tmp_path / "cx4.asm").exists()


def test_program_may_not_overlap_code(tmp_path):
    rom = program_rom([0xFC00])
    cm = trace(rom, [], Hints(cx4_programs=[Cx4Program(AT, 0x200, [AT])]))
    cm.offset_words[AT + 0x100] = (AT, AT)
    with pytest.raises(ValueError, match="Cx4"):
        emit(rom, cm, Symbols(rom={}, ram={}), tmp_path)


def test_stop_in_the_program_is_a_problem():
    rom = program_rom([0x6360, 0x0A00])
    hints = Hints(cx4_programs=[Cx4Program(AT, 0x200, [AT])])
    cm = trace(rom, [], hints)
    assert [(p.kind, p.at) for p in validate(rom, hints, cm, Symbols(rom={}, ram={}))] == [("cx4_programs", AT + 2)]
