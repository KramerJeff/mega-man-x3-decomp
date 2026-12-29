import pytest

from tests.helpers import assemble, make_rom
from tools.emit import emit
from tools.hints import Hints, RamCode, load_hints
from tools.ram_code import RamBlocks
from tools.symbols import Symbols
from tools.trace import Entry, trace, vector_entries

BLOCK = RamCode(0x9000, 0x7E2000, 0x10)


def run(chunks, hints, entry=0x8000):
    return trace(make_rom(chunks), [Entry(entry, True, True)], hints)


def emitted(chunks, hints, tmp_path, symbols=None):
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    emit(rom, cm, symbols or Symbols(), tmp_path)
    assert assemble(tmp_path / "main.asm") == rom
    return (tmp_path / "bank_00.asm").read_text().splitlines()


def test_run_addresses_become_rom_addresses():
    blocks = RamBlocks([BLOCK])
    assert blocks.to_rom(0x7E2000) == 0x9000
    assert blocks.to_rom(0x7E200F) == 0x900F
    assert blocks.to_rom(0x7E2010) == 0x7E2010
    assert blocks.to_rom(0x8000) == 0x8000


def test_low_ram_mirrors_in_system_banks_are_the_same_place():
    blocks = RamBlocks([RamCode(0x9000, 0x7E1FF0, 0x10)])
    assert blocks.to_rom(0x1FF4) == 0x9004
    assert blocks.to_rom(0x801FF4) == 0x9004


def test_rom_addresses_become_run_addresses():
    blocks = RamBlocks([BLOCK])
    assert blocks.to_run(0x9003) == 0x7E2003
    assert blocks.to_run(0x9010) == 0x9010


def test_long_call_into_ram_traces_the_rom_copy():
    cm = run({0x8000: b"\x22\x00\x20\x7E\x60", 0x9000: b"\x6B"}, Hints(ram_code=[BLOCK]))
    assert 0x9000 in cm.instrs and cm.stops == [] and cm.unused_hints == []


def test_without_the_hint_a_call_into_ram_stops():
    cm = run({0x8000: b"\x22\x00\x20\x7E\x60"}, Hints())
    assert [s.reason for s in cm.stops] == ["non_rom_target"]


def test_short_call_inside_the_block_stays_inside_it():
    cm = run({0x8000: b"\x5C\x00\x20\x7E", 0x9000: b"\x20\x08\x20\x60", 0x9008: b"\x60"}, Hints(ram_code=[BLOCK]))
    assert 0x9008 in cm.instrs and cm.stops == []


def test_jump_table_inside_the_block_is_found():
    chunks = {0x8000: b"\x5C\x00\x20\x7E", 0x9000: b"\x7C\x03\x20\x07\x20\x08\x20\x60\x60"}
    cm = run(chunks, Hints(ram_code=[BLOCK]))
    assert cm.indirect_targets == {0x9000: [0x9007, 0x9008]}
    assert cm.stops == []


def test_unreached_block_is_unused():
    cm = run({0x8000: b"\x60"}, Hints(ram_code=[BLOCK]))
    assert cm.unused_hints == [("ram_code", "$00:9000")]


def test_vectors_into_ram_are_entries():
    blocks = RamBlocks([RamCode(0x9000, 0x7E1FF0, 0x20)])
    rom = make_rom({0xFFEA: b"\xF0\x1F", 0xFFFC: b"\x00\x80"})
    entries, skipped = vector_entries(rom, blocks)
    assert 0x9000 in [e.addr for e in entries]
    assert "NMI" not in [name for name, _ in skipped]


def test_block_is_written_with_its_run_address(tmp_path):
    chunks = {0x8000: b"\x22\x00\x20\x7E\x60", 0x9000: b"\x20\x04\x20\x6B\x60"}
    lines = emitted(chunks, Hints(ram_code=[BLOCK]), tmp_path)
    assert "jsl.l code_009000" in lines
    assert "jsr.w code_009004" in lines
    at = lines.index("base $7E2000")
    assert lines[at + 1] == "code_009000:"
    assert "base off" in lines[at:]


def test_two_touching_blocks_build(tmp_path):
    chunks = {0x8000: b"\x22\x00\x20\x7E\x22\x00\x30\x7E\x60", 0x9000: b"\x6B\x6B"}
    hints = Hints(ram_code=[RamCode(0x9000, 0x7E2000, 1), RamCode(0x9001, 0x7E3000, 1)])
    lines = emitted(chunks, hints, tmp_path)
    assert lines.index("base off") < lines.index("base $7E3000")


def test_block_at_the_end_of_a_bank_is_closed(tmp_path):
    chunks = {0x8000: b"\x22\x00\x20\x7E\x60", 0xFF80: b"\x6B"}
    lines = emitted(chunks, Hints(ram_code=[RamCode(0xFF80, 0x7E2000, 0x80)]), tmp_path)
    assert lines[-1] == "base off"


def test_code_that_copies_the_block_uses_its_load_address(tmp_path):
    chunks = {0x8000: b"\xBF\x00\x90\x00\xBF\x04\x90\x00\x22\x00\x20\x7E\x60", 0x9000: b"\x20\x04\x20\x6B\x60"}
    lines = emitted(chunks, Hints(ram_code=[BLOCK]), tmp_path)
    assert "lda.l load_009000,x" in lines
    assert "lda.l load_009000+4,x" in lines
    assert lines.index("load_009000:") < lines.index("base $7E2000")


def test_named_block_names_its_load_label(tmp_path):
    chunks = {0x8000: b"\xBF\x00\x90\x00\x22\x00\x20\x7E\x60", 0x9000: b"\x6B"}
    lines = emitted(chunks, Hints(ram_code=[BLOCK]), tmp_path, Symbols(rom={0x9000: "handler"}))
    assert "lda.l load_handler,x" in lines
    assert "jsl.l handler" in lines


def test_jump_table_inside_the_block_is_labelled(tmp_path):
    chunks = {0x8000: b"\x5C\x00\x20\x7E", 0x9000: b"\x7C\x03\x20\x07\x20\x08\x20\x60\x60"}
    lines = emitted(chunks, Hints(ram_code=[BLOCK]), tmp_path)
    assert "jmp.w (jtbl_009003,x)" in lines
    assert "dw code_009007" in lines


def test_vector_into_the_block_is_labelled(tmp_path):
    hints = Hints(ram_code=[RamCode(0x9000, 0x1FF0, 0x10)])
    chunks = {0x8000: b"\x5C\xF0\x1F\x00", 0x9000: b"\x40", 0xFFEA: b"\xF0\x1F"}
    lines = emitted(chunks, hints, tmp_path)
    assert "dw code_009000" in lines


def write(tmp_path, text):
    path = tmp_path / "hints.yaml"
    path.write_text(text)
    return str(path)


def test_ram_code_hint_is_read(tmp_path):
    hints = load_hints(write(tmp_path, "ram_code:\n- {source: $08:8000, run: $7E:2000, size: 0x5DE}\n"))
    assert hints.ram_code == [RamCode(0x088000, 0x7E2000, 0x5DE)]


@pytest.mark.parametrize("item, message", [
    ("{source: $08:8000, run: $08:9000, size: 4}", "run"),
    ("{source: $7E:8000, run: $7E:2000, size: 4}", "source"),
    ("{source: $08:FFFE, run: $7E:2000, size: 4}", "bank"),
    ("{source: $08:8000, run: $7E:2000, size: 0}", "size"),
])
def test_bad_ram_code_hints_are_refused(tmp_path, item, message):
    with pytest.raises(ValueError, match=message):
        load_hints(write(tmp_path, f"ram_code:\n- {item}\n"))


def test_overlapping_blocks_are_refused(tmp_path):
    text = "ram_code:\n- {source: $08:8000, run: $7E:2000, size: 4}\n- {source: $08:8002, run: $7E:3000, size: 4}\n"
    with pytest.raises(ValueError, match="overlap"):
        load_hints(write(tmp_path, text))
