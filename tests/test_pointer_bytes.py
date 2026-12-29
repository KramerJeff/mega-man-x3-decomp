import pytest

from tests.helpers import assemble, make_rom
from tools.emit import emit
from tools.hints import Cx4Program, Hints, PointerBytes, PointerTable, load_hints
from tools.symbols import Symbols
from tools.trace import Entry, trace

DATA = b"\x49\x04\x4A\x90\x4B\x01"


def built(tmp_path, chunks, **hints):
    rom = make_rom({0x008000: b"\x60", 0x009000: DATA, **chunks}, size=0x10000)
    hints = Hints(pointer_bytes=[PointerBytes(0x009001, 0x009003, 0x01)], **hints)
    written = emit(rom, trace(rom, [], hints), Symbols(rom={}, ram={}), tmp_path)
    assert assemble(written[0]) == rom
    return (tmp_path / "bank_00.asm").read_text() + (tmp_path / "bank_01.asm").read_text()


def test_split_bytes_follow_their_label(tmp_path):
    text = built(tmp_path, {0x019004: b"\x33"})
    assert "db data_019004&$FF\ndb $4A\ndb (data_019004>>8)&$FF\n" in text
    assert "data_019004:\ndb $33" in text


def test_split_bytes_can_name_a_cx4_routine(tmp_path):
    program = b"\x00\xFC" + b"\xFF\xFF" * 0xFF
    text = built(tmp_path, {0x019004: program}, cx4_programs=[Cx4Program(0x019004, 0x100, [0x019004])])
    assert "db cx4_019004&$FF\n" in text and "data_019004" not in text


def test_hint_file(tmp_path):
    path = tmp_path / "hints.yaml"
    path.write_text("pointer_bytes:\n- {lo: $00:9001, hi: $00:9003, bank: 0x01}\n")
    assert load_hints(str(path)).pointer_bytes == [PointerBytes(0x009001, 0x009003, 0x01)]


def test_a_byte_inside_code_is_an_error(tmp_path):
    rom = make_rom({0x008000: b"\x60"}, size=0x10000)
    hints = Hints(entries=[], pointer_bytes=[PointerBytes(0x008000, 0x009003, 0x01)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    with pytest.raises(ValueError, match=r"\$00:8000"):
        emit(rom, cm, Symbols(rom={}, ram={}), tmp_path)


def test_distances_are_written_from_the_bank_start(tmp_path):
    rom = make_rom({0x008000: b"\xAF\x02\x90\x00\x60", 0x009000: b"\x03\x10\x00\x55"}, size=0x10000)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(pointer_tables=[PointerTable([0x009000], "sound_streams", count=1)]))
    cm.distances = {0x009000: 0x009003}
    written = emit(rom, cm, Symbols(rom={}, ram={}), tmp_path)
    assert assemble(written[0]) == rom
    text = (tmp_path / "bank_00.asm").read_text()
    assert "data_009000:\ndl data_009003-$008000\ndata_009003:\n" in text
    assert "lda.l data_009000+2" in text
