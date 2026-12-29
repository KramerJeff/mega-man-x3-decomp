import pytest

from tests.helpers import assemble, make_rom
from tests.test_offset_words import demo_form
from tools.emit import emit
from tools.hints import DataTable, Hints, OffsetTable
from tools.rom import snes_to_pc
from tools.symbols import Symbols
from tools.trace import Entry, trace

pytestmark = pytest.mark.usefixtures("demo_form")


def _anim_rom():
    data = bytes([4, 0, 9, 0]) + bytes([1, 0x85, 3, 0xFD, 0xFF]) + bytes([2, 0x05, 3, 2, 0x85, 4, 0xFA, 0xFF])
    return make_rom({0x018000: b"\x60", 0x019000: data})


def test_offset_words_are_emitted_against_their_base(tmp_path):
    rom = _anim_rom()
    hints = Hints(offset_tables=[OffsetTable(0x019000, 0x019010, "demo", "demo")])
    cm = trace(rom, [Entry(0x018000, True, True)], hints)
    assert cm.offset_words[0x019000] == (0x019004, 0x019000)
    result = emit(rom, cm, Symbols(), tmp_path / "asm")
    text = (tmp_path / "asm" / "bank_01.asm").read_text()
    assert "dw data_019004-data_019000" in text and "dw data_019009-data_019000" in text
    assert "dw (data_019004-data_019007)&$FFFF" in text
    assert result.offset_words == 4
    assert assemble(tmp_path / "asm" / "main.asm") == rom


def test_a_read_inside_an_offset_word_is_the_word_plus_one(tmp_path):
    rom = bytearray(_anim_rom())
    at = snes_to_pc(0x018000)
    rom[at:at + 5] = bytes([0xAF, 0x01, 0x90, 0x01, 0x60])
    rom = bytes(rom)
    hints = Hints(offset_tables=[OffsetTable(0x019000, 0x019010, "demo", "demo")])
    emit(rom, trace(rom, [Entry(0x018000, True, True)], hints), Symbols(), tmp_path / "asm")
    assert "lda.l data_019000+1" in (tmp_path / "asm" / "bank_01.asm").read_text()
    assert assemble(tmp_path / "asm" / "main.asm") == rom


def test_a_data_table_entry_inside_an_offset_word_is_the_word_plus_one(tmp_path):
    rom = bytearray(_anim_rom())
    at = snes_to_pc(0x01A000)
    rom[at:at + 2] = bytes([0x03, 0x90])
    rom = bytes(rom)
    hints = Hints(offset_tables=[OffsetTable(0x019000, 0x019010, "demo", "demo")], data_tables=[DataTable(0x01A000, 1, 0x01)])
    emit(rom, trace(rom, [Entry(0x018000, True, True)], hints), Symbols(), tmp_path / "asm")
    assert "dw data_019002+1" in (tmp_path / "asm" / "bank_01.asm").read_text()
    assert assemble(tmp_path / "asm" / "main.asm") == rom


def test_offset_words_follow_an_insert_inside_the_table(tmp_path):
    rom = _anim_rom()
    hints = Hints(offset_tables=[OffsetTable(0x019000, 0x019010, "demo", "demo")])
    emit(rom, trace(rom, [Entry(0x018000, True, True)], hints), Symbols(), tmp_path / "asm")
    path = tmp_path / "asm" / "bank_01.asm"
    lines = path.read_text().splitlines()
    lines.insert(lines.index("data_019009:"), "db $00")
    lines[-1] = lines[-1][:lines[-1].rindex(",")]
    path.write_text("\n".join(lines) + "\n")
    built = assemble(tmp_path / "asm" / "main.asm")
    at = snes_to_pc(0x019000)
    assert built[at:at + 4] == bytes([4, 0, 10, 0])
    assert built[at + 7:at + 9] == b"\xFD\xFF" and built[at + 16:at + 18] == b"\xFA\xFF"
